// Presilha letreiro - passo 3: cena e sticker chegam do app por Bluetooth.
// A placa guarda a ultima cena recebida e volta nela ao ligar.
// Texto com fonte pixel (com acentos), cores, rolagem e piscar,
// seguindo as mesmas regras da pre-visualizacao do app.
//
// Botao GPIO35: toque curto vira a tela para o outro lado da cabeca;
// segurar 2 segundos desliga (dorme). Um toque nele liga de novo.
// Botao BOOT (GPIO0): toque curto troca entre as cenas de exemplo;
// segurar 1 segundo mostra a carga da bateria na tela.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <JPEGDEC.h>
#include <LittleFS.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "fonte_normal.h"
#include "fonte_pixel.h"

const int BOTAO_CENA = 0;
const int BOTAO_LADO = 35;

const int TELA_L = 240;
const int TELA_A = 135;

// Tempos do piscar (iguais aos do app), em milissegundos
const int PISCA_ACESO = 500;
const int PISCA_APAGADO = 300;

enum Rolagem { PARADO, ESQUERDA, DIREITA, CIMA, BAIXO };
enum Piscar { PISCA_NAO, PISCA_TEXTO, PISCA_FUNDO, PISCA_TUDO };

struct Cena {
  const char *texto;
  uint8_t tamanho;      // 1 a 6 (cada ponto da letra vira um quadrado desse tamanho)
  uint32_t corTexto;    // 0xRRGGBB
  uint32_t corFundo;    // 0xRRGGBB
  Rolagem rolagem;
  uint16_t velocidade;  // pixels por segundo
  Piscar piscar;
  bool temImagem;       // a cena usa o sticker guardado?
  bool temVideo;        // a cena usa o video guardado?
  int16_t vidX, vidY;   // canto de cima-esquerda do video na tela
  int16_t imgX, imgY;   // canto de cima-esquerda do sticker na tela
  bool fonteNormal;     // false = fonte pixel
};

// Fonte normal: qual desenho usar e quanto ampliar, para cada tamanho de 1 a 6
// (10, 20, 30, 40, 50 e 60 pontos)
const uint8_t NORMAL_QUAL[6] = {0, 1, 3, 1, 2, 3};
const uint8_t NORMAL_AMPLIA[6] = {1, 1, 1, 2, 2, 2};

void aplicarLado();

// Enderecos do Bluetooth (o app usa os mesmos)
#define UUID_SERVICO "7c1a0001-5e3b-4f6a-9d2c-1b8e4a6f0c11"
#define UUID_CANAL "7c1a0002-5e3b-4f6a-9d2c-1b8e4a6f0c11"
#define UUID_BATERIA "7c1a0004-5e3b-4f6a-9d2c-1b8e4a6f0c11"
#define UUID_RESULTADO "7c1a0005-5e3b-4f6a-9d2c-1b8e4a6f0c11"

// Medicao da bateria (pinos da T-Display)
const int PINO_BATERIA = 34;
const int PINO_LIGA_MEDICAO = 14;
const char *ARQUIVO_CENA = "/cena.json";
const char *ARQUIVO_IMAGEM = "/img.bin";
const char *ARQUIVO_VIDEO = "/video.bin";

// Video: "VID1", ms por quadro (16 bits), total de quadros (16 bits),
// depois cada quadro como tamanho (32 bits) + uma foto JPEG 240x135.
const size_t VIDEO_MAX = 1200000;
const uint32_t QUADRO_MAX = 24000;
const int MAX_QUADROS = 120;

// Resposta para o app depois de um envio
const uint8_t RES_OK = 1, RES_DEFEITO = 2, RES_SEM_ESPACO = 3, RES_RECEBENDO = 4;

// Sticker: 4 bytes (largura, altura) + um numero de 16 bits por ponto.
// Pontos com esta cor sao transparentes.
const uint16_t COR_TRANSPARENTE = 0xF81F;
const size_t IMAGEM_MAX = 4 + (size_t)TELA_L * TELA_A * 2;

// Cenas de exemplo (botao BOOT). A cena de verdade vem do app.
const Cena CENAS[] = {
    {"OLÁ, EVENTO!", 3, 0xFFFFFF, 0x29366F, ESQUERDA, 60, PISCA_NAO},
    {"TESTE", 4, 0xFFCD75, 0xB13E53, PARADO, 60, PISCA_TEXTO},
    {"SUBINDO", 3, 0x1A1C2C, 0xA7F070, CIMA, 60, PISCA_NAO},
    {"PISCA TUDO", 2, 0x000000, 0x73EFF7, DIREITA, 120, PISCA_TUDO},
};
const int TOTAL_CENAS = sizeof(CENAS) / sizeof(CENAS[0]);

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite tela = TFT_eSprite(&tft);  // desenha tudo aqui e manda de uma vez (sem piscar)
Preferences memoria;

Cena cena;
uint8_t letras[200];   // texto ja convertido para os codigos da fonte
int totalLetras = 0;
int cenaAtual = 0;
bool invertido = false;
uint32_t inicioCena = 0;

// O que esta chegando pelo Bluetooth
uint8_t recebido[4096];
size_t recebidoTam = 0;
size_t esperadoTam = 0;
bool recebendo = false;
volatile bool chegouCena = false;  // avisa o loop que uma cena inteira chegou
char textoRecebido[400];
uint8_t tipoRecebendo = 0;         // 1 = cena, 2 = sticker, 3 = video
File arqRecebendo;                 // o video vai direto para a memoria flash
uint32_t crcEsperado = 0, crcAtual = 0;
volatile bool chegouVideo = false;
NimBLECharacteristic *canalResultado = nullptr;

// Video guardado: so o quadro da vez fica na memoria
JPEGDEC jpeg;
File videoArq;
uint32_t vidInicio[MAX_QUADROS];
uint32_t vidTam[MAX_QUADROS];
int vidTotal = 0;
int vidMs = 100;
int vidQuadroCarregado = -1;
uint8_t *vidBuf = nullptr;
volatile bool vidPronto = false;

// Sticker guardado na memoria
uint8_t *imgDados = nullptr;
size_t imgTam = 0;
int imgL = 0, imgA = 0;
volatile bool imgPronta = false;
volatile bool chegouImagem = false;
SemaphoreHandle_t trava;  // evita desenhar o sticker enquanto ele e trocado
NimBLECharacteristic *canalBateria = nullptr;

// Conferencia dos dados recebidos (CRC32, o mesmo calculo do app)
uint32_t crcTabela[256];

void prepararCrc() {
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t c = i;
    for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320 ^ (c >> 1) : c >> 1;
    crcTabela[i] = c;
  }
}

uint32_t crcSomar(uint32_t crc, const uint8_t *dados, size_t n) {
  crc = ~crc;
  while (n--) crc = crcTabela[(crc ^ *dados++) & 0xFF] ^ (crc >> 8);
  return ~crc;
}

void avisarApp(uint8_t resultado) {
  if (canalResultado != nullptr) canalResultado->setValue(&resultado, 1);
}

// Solta o sticker da memoria (o video e o sticker nao cabem juntos).
void soltarImagem() {
  imgPronta = false;
  free(imgDados);
  imgDados = nullptr;
  imgTam = 0;
}

void fecharVideo() {
  vidPronto = false;
  if (videoArq) videoArq.close();
  free(vidBuf);
  vidBuf = nullptr;
  vidTotal = 0;
  vidQuadroCarregado = -1;
}

// Abre o video guardado e anota onde comeca cada quadro.
bool abrirVideo() {
  fecharVideo();
  videoArq = LittleFS.open(ARQUIVO_VIDEO, "r");
  if (!videoArq) return false;

  uint8_t cab[8];
  if (videoArq.read(cab, 8) != 8 || memcmp(cab, "VID1", 4) != 0) {
    fecharVideo();
    return false;
  }
  const int ms = cab[4] | (cab[5] << 8);
  const int total = cab[6] | (cab[7] << 8);
  if (total < 1 || total > MAX_QUADROS) {
    fecharVideo();
    return false;
  }

  const uint32_t tamanhoArquivo = videoArq.size();
  uint32_t pos = 8, maior = 0;
  for (int i = 0; i < total; i++) {
    uint8_t t[4];
    videoArq.seek(pos);
    if (videoArq.read(t, 4) != 4) {
      fecharVideo();
      return false;
    }
    const uint32_t tam = t[0] | (t[1] << 8) | (t[2] << 16) | ((uint32_t)t[3] << 24);
    if (tam == 0 || tam > QUADRO_MAX || pos + 4 + tam > tamanhoArquivo) {
      fecharVideo();
      return false;
    }
    vidInicio[i] = pos + 4;
    vidTam[i] = tam;
    if (tam > maior) maior = tam;
    pos += 4 + tam;
  }

  vidBuf = (uint8_t *)malloc(maior);
  if (vidBuf == nullptr) {
    fecharVideo();
    return false;
  }
  vidTotal = total;
  vidMs = ms >= 20 ? ms : 100;
  vidPronto = true;
  return true;
}

// Carga aproximada da bateria, de 0 a 100. No USB costuma marcar 100.
uint8_t lerBateria() {
  const int mv = analogReadMilliVolts(PINO_BATERIA) * 2;  // a placa divide por 2
  const int pct = (mv - 3300) * 100 / (4150 - 3300);      // 3,3 V vazia; 4,15 V cheia
  return (uint8_t)constrain(pct, 0, 100);
}

uint16_t cor565(uint32_t rgb) {
  return tft.color565((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

// Converte o texto (UTF-8) para os codigos da fonte, incluindo acentos.
void prepararTexto(const char *texto) {
  totalLetras = 0;
  const uint8_t *p = (const uint8_t *)texto;
  while (*p && totalLetras < (int)sizeof(letras)) {
    uint8_t letra = '?';
    if (*p < 0x80) {
      letra = *p++;
    } else if ((*p == 0xC2 || *p == 0xC3) && (p[1] & 0xC0) == 0x80) {
      letra = ((*p & 0x03) << 6) | (p[1] & 0x3F);  // letras acentuadas
      p += 2;
    } else {
      p++;  // caractere que a fonte nao tem (emoji etc.): vira "?"
      while ((*p & 0xC0) == 0x80) p++;
    }
    if (letra < 0x20) letra = ' ';
    letras[totalLetras++] = letra;
  }
}

void usarCena(const Cena &nova) {
  cena = nova;
  if (cena.tamanho < 1) cena.tamanho = 1;
  if (cena.tamanho > 6) cena.tamanho = 6;
  prepararTexto(cena.texto);
  inicioCena = millis();
}

uint32_t lerCor(const char *hex) {  // "#RRGGBB"
  if (hex[0] == '#') hex++;
  return strtoul(hex, nullptr, 16);
}

// Le a cena no formato que o app envia. Devolve false se vier quebrada.
// [aoVivo] = acabou de chegar do app (so ai o lado da tela e trocado).
bool lerCenaJson(const uint8_t *dados, size_t tamanho, bool aoVivo = false) {
  JsonDocument doc;
  if (deserializeJson(doc, (const char *)dados, tamanho)) return false;

  Cena nova = {textoRecebido, 3, 0xFFFFFF, 0x000000, PARADO, 60, PISCA_NAO};
  textoRecebido[0] = 0;
  nova.corFundo = lerCor(doc["bg"] | "#000000");

  for (JsonObject camada : doc["layers"].as<JsonArray>()) {
    if (strcmp(camada["type"] | "", "text") == 0) {
      strlcpy(textoRecebido, camada["value"] | "", sizeof(textoRecebido));
      nova.tamanho = camada["size"] | 3;
      nova.corTexto = lerCor(camada["color"] | "#FFFFFF");
      nova.fonteNormal = strcmp(camada["font"] | "pixel", "normal") == 0;
    } else if (strcmp(camada["type"] | "", "video") == 0) {
      nova.temVideo = true;
      nova.vidX = constrain((int)(camada["x"] | 0), 0, TELA_L - 1);
      nova.vidY = constrain((int)(camada["y"] | 0), 0, TELA_A - 1);
    } else if (strcmp(camada["type"] | "", "image") == 0) {
      nova.temImagem = true;
      nova.imgX = camada["x"] | 0;
      nova.imgY = camada["y"] | 0;
    }
  }

  const char *modo = doc["anim"]["mode"] | "none";
  if (strcmp(modo, "scroll_left") == 0) nova.rolagem = ESQUERDA;
  else if (strcmp(modo, "scroll_right") == 0) nova.rolagem = DIREITA;
  else if (strcmp(modo, "scroll_up") == 0) nova.rolagem = CIMA;
  else if (strcmp(modo, "scroll_down") == 0) nova.rolagem = BAIXO;
  nova.velocidade = doc["anim"]["speed"] | 60;

  const char *alvo = doc["anim"]["blink"]["target"] | "";
  if (strcmp(alvo, "text") == 0) nova.piscar = PISCA_TEXTO;
  else if (strcmp(alvo, "bg") == 0) nova.piscar = PISCA_FUNDO;
  else if (strcmp(alvo, "all") == 0) nova.piscar = PISCA_TUDO;

  // Lado da cabeca escolhido no app
  if (aoVivo && !doc["flip"].isNull()) {
    const bool virar = doc["flip"] | false;
    if (virar != invertido) {
      invertido = virar;
      memoria.putBool("invertido", invertido);
      aplicarLado();
    }
  }

  usarCena(nova);
  return true;
}

void salvarCena(const uint8_t *dados, size_t tamanho) {
  File arquivo = LittleFS.open(ARQUIVO_CENA, "w");
  if (!arquivo) return;
  arquivo.write(dados, tamanho);
  arquivo.close();
}

// Confere se o sticker recebido esta inteiro e anota o tamanho dele.
bool validarImagem() {
  if (imgDados == nullptr || imgTam < 4) return false;
  const int l = imgDados[0] | (imgDados[1] << 8);
  const int a = imgDados[2] | (imgDados[3] << 8);
  if (l < 1 || l > TELA_L || a < 1 || a > TELA_A) return false;
  if (imgTam != 4 + (size_t)l * a * 2) return false;
  imgL = l;
  imgA = a;
  return true;
}

void salvarImagem() {
  File arquivo = LittleFS.open(ARQUIVO_IMAGEM, "w");
  if (!arquivo) return;
  arquivo.write(imgDados, imgTam);
  arquivo.close();
}

void carregarImagemSalva() {
  File arquivo = LittleFS.open(ARQUIVO_IMAGEM, "r");
  if (!arquivo) return;
  const size_t tamanho = arquivo.size();
  if (tamanho >= 4 && tamanho <= IMAGEM_MAX) {
    imgDados = (uint8_t *)malloc(tamanho);
    if (imgDados != nullptr) {
      imgTam = arquivo.read(imgDados, tamanho);
      imgPronta = validarImagem();
    }
  }
  arquivo.close();
}

bool carregarCenaSalva() {
  File arquivo = LittleFS.open(ARQUIVO_CENA, "r");
  if (!arquivo) return false;
  const size_t tamanho = arquivo.read(recebido, sizeof(recebido));
  arquivo.close();
  return tamanho > 0 && lerCenaJson(recebido, tamanho);
}

// Recebe os pedacos que o app manda. O primeiro byte diz o que e:
//   'B' comeco (tipo + tamanho total)   'D' pedaco de dados   'E' fim
class RecebeDoApp : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *canal) override {
    NimBLEAttValue valor = canal->getValue();
    const uint8_t *d = valor.data();
    const size_t n = valor.length();
    if (n == 0) return;

    if (d[0] == 'B' && n >= 6) {
      if (arqRecebendo) arqRecebendo.close();  // envio anterior que nao terminou
      tipoRecebendo = d[1];
      esperadoTam = (size_t)d[2] | ((size_t)d[3] << 8) | ((size_t)d[4] << 16) |
                    ((size_t)d[5] << 24);
      recebidoTam = 0;
      recebendo = false;
      avisarApp(RES_RECEBENDO);
      if (tipoRecebendo == 3 && n >= 10 && esperadoTam > 8 && esperadoTam <= VIDEO_MAX) {
        crcEsperado = (uint32_t)d[6] | ((uint32_t)d[7] << 8) | ((uint32_t)d[8] << 16) |
                      ((uint32_t)d[9] << 24);
        crcAtual = 0;
        // O video novo substitui o video e o sticker antigos
        xSemaphoreTake(trava, portMAX_DELAY);
        fecharVideo();
        soltarImagem();
        LittleFS.remove(ARQUIVO_VIDEO);
        LittleFS.remove(ARQUIVO_IMAGEM);
        xSemaphoreGive(trava);

        const size_t livre = LittleFS.totalBytes() - LittleFS.usedBytes();
        if (esperadoTam + 16384 > livre) {
          avisarApp(RES_SEM_ESPACO);
        } else {
          arqRecebendo = LittleFS.open(ARQUIVO_VIDEO, "w");
          recebendo = (bool)arqRecebendo;
        }
      } else if (tipoRecebendo == 1) {
        recebendo = esperadoTam > 0 && esperadoTam <= sizeof(recebido);
      } else if (tipoRecebendo == 2 && esperadoTam > 4 && esperadoTam <= IMAGEM_MAX) {
        // Troca o sticker: solta o antigo e reserva espaco para o novo
        xSemaphoreTake(trava, portMAX_DELAY);
        fecharVideo();  // o sticker novo substitui o video
        LittleFS.remove(ARQUIVO_VIDEO);
        imgPronta = false;
        free(imgDados);
        imgDados = (uint8_t *)malloc(esperadoTam);
        xSemaphoreGive(trava);
        recebendo = imgDados != nullptr;
      }
    } else if (d[0] == 'D' && recebendo && tipoRecebendo == 3) {
      if (recebidoTam + (n - 1) <= esperadoTam &&
          arqRecebendo.write(d + 1, n - 1) == n - 1) {
        crcAtual = crcSomar(crcAtual, d + 1, n - 1);
        recebidoTam += n - 1;
      } else {
        recebendo = false;
      }
    } else if (d[0] == 'D' && recebendo) {
      uint8_t *destino = tipoRecebendo == 1 ? recebido : imgDados;
      if (recebidoTam + (n - 1) <= esperadoTam) {
        memcpy(destino + recebidoTam, d + 1, n - 1);
        recebidoTam += n - 1;
      } else {
        recebendo = false;  // veio mais do que o combinado: descarta
      }
    } else if (d[0] == 'E') {
      if (tipoRecebendo == 3) {
        if (arqRecebendo) arqRecebendo.close();
        if (recebendo && recebidoTam == esperadoTam && crcAtual == crcEsperado) {
          chegouVideo = true;  // o loop abre o video
          avisarApp(RES_OK);
        } else {
          LittleFS.remove(ARQUIVO_VIDEO);
          avisarApp(RES_DEFEITO);
        }
        recebendo = false;
        return;
      }
      avisarApp(recebendo && recebidoTam == esperadoTam ? RES_OK : RES_DEFEITO);
      if (recebendo && recebidoTam == esperadoTam) {
        if (tipoRecebendo == 1) {
          chegouCena = true;
        } else {
          imgTam = recebidoTam;
          chegouImagem = true;
        }
      }
      recebendo = false;
    }
  }
};

void iniciarBluetooth() {
  NimBLEDevice::init("Presilha");
  NimBLEDevice::setMTU(247);
  NimBLEServer *servidor = NimBLEDevice::createServer();
  servidor->advertiseOnDisconnect(true);  // volta a aparecer para o app

  NimBLEService *servico = servidor->createService(UUID_SERVICO);
  NimBLECharacteristic *canal =
      servico->createCharacteristic(UUID_CANAL,
                                    NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
  canal->setCallbacks(new RecebeDoApp());

  canalResultado = servico->createCharacteristic(UUID_RESULTADO, NIMBLE_PROPERTY::READ);
  avisarApp(0);

  canalBateria = servico->createCharacteristic(UUID_BATERIA, NIMBLE_PROPERTY::READ);
  uint8_t carga = lerBateria();
  canalBateria->setValue(&carga, 1);
  servico->start();

  NimBLEAdvertising *anuncio = NimBLEDevice::getAdvertising();
  anuncio->addServiceUUID(UUID_SERVICO);
  anuncio->setScanResponse(true);
  anuncio->start();
}

// Largura do texto inteiro na tela, em pixels.
int medirTexto() {
  if (!cena.fonteNormal) return totalLetras * 8 * cena.tamanho;
  const FonteNormal &f = FONTES_NORMAIS[NORMAL_QUAL[cena.tamanho - 1]];
  const int amplia = NORMAL_AMPLIA[cena.tamanho - 1];
  int soma = 0;
  for (int i = 0; i < totalLetras; i++) {
    soma += pgm_read_byte(&f.larguras[letras[i] - 0x20]) * amplia;
  }
  return soma;
}

void desenharTextoNormal(int x0, int y0, uint16_t cor) {
  const FonteNormal &f = FONTES_NORMAIS[NORMAL_QUAL[cena.tamanho - 1]];
  const int e = NORMAL_AMPLIA[cena.tamanho - 1];
  const int yTopo = y0 + f.topo * e;
  int x = x0;
  for (int i = 0; i < totalLetras; i++) {
    const int letra = letras[i] - 0x20;
    const int largura = pgm_read_byte(&f.larguras[letra]);
    if (largura > 0 && x + largura * e > 0 && x < TELA_L) {
      const uint8_t *desenho = f.bits + pgm_read_word(&f.inicio[letra]);
      const int bytesPorLinha = (largura + 7) / 8;
      for (int linha = 0; linha < f.altura; linha++) {
        const uint8_t *bitsLinha = desenho + linha * bytesPorLinha;
        for (int col = 0; col < largura; col++) {
          if (pgm_read_byte(&bitsLinha[col / 8]) & (0x80 >> (col % 8))) {
            tela.fillRect(x + col * e, yTopo + linha * e, e, e, cor);
          }
        }
      }
    }
    x += largura * e;
  }
}

void desenharTexto(int x0, int y0, uint16_t cor) {
  if (cena.fonteNormal) {
    desenharTextoNormal(x0, y0, cor);
    return;
  }
  const int t = cena.tamanho;
  const int passo = 8 * t;
  for (int i = 0; i < totalLetras; i++) {
    const int gx = x0 + i * passo;
    if (gx + passo <= 0 || gx >= TELA_L) continue;  // fora da tela
    const uint8_t *desenho = FONTE_PIXEL[letras[i] - 0x20];
    for (int linha = 0; linha < 8; linha++) {
      const uint8_t bits = pgm_read_byte(&desenho[linha]);
      if (!bits) continue;
      for (int col = 0; col < 8; col++) {
        if (bits & (0x80 >> col)) {
          tela.fillRect(gx + col * t, y0 + linha * t, t, t, cor);
        }
      }
    }
  }
}

// Desenha o sticker ponto a ponto, pulando os transparentes.
void desenharImagem() {
  const uint16_t *pontos = (const uint16_t *)(imgDados + 4);
  for (int j = 0; j < imgA; j++) {
    const int y = cena.imgY + j;
    if (y < 0 || y >= TELA_A) continue;
    const uint16_t *linha = pontos + j * imgL;
    for (int i = 0; i < imgL; i++) {
      const int x = cena.imgX + i;
      if (x < 0 || x >= TELA_L) continue;
      if (linha[i] != COR_TRANSPARENTE) tela.drawPixel(x, y, linha[i]);
    }
  }
}

// Copia cada pedaco da foto decodificada direto para a tela.
int desenharBlocoJpeg(JPEGDRAW *bloco) {
  uint16_t *destino = (uint16_t *)tela.getPointer();
  int largura = bloco->iWidth;
  if (bloco->x + largura > TELA_L) largura = TELA_L - bloco->x;
  if (largura <= 0 || bloco->x < 0) return 1;
  for (int j = 0; j < bloco->iHeight; j++) {
    const int y = bloco->y + j;
    if (y < 0) continue;
    if (y >= TELA_A) break;
    memcpy(destino + y * TELA_L + bloco->x, bloco->pPixels + j * bloco->iWidth, largura * 2);
  }
  return 1;
}

void desenharVideo(uint32_t ms) {
  if (tela.getColorDepth() != 16 || vidTotal == 0) return;
  const int q = (ms / vidMs) % vidTotal;
  if (q != vidQuadroCarregado) {
    vidQuadroCarregado = -1;
    videoArq.seek(vidInicio[q]);
    if (videoArq.read(vidBuf, vidTam[q]) != (int)vidTam[q]) return;
    vidQuadroCarregado = q;
  }
  if (jpeg.openRAM(vidBuf, vidTam[q], desenharBlocoJpeg)) {
    jpeg.setPixelType(RGB565_BIG_ENDIAN);  // mesmo formato que a tela guarda
    jpeg.decode(cena.vidX, cena.vidY, 0);
    jpeg.close();
  }
}

void desenharCena() {
  const uint32_t ms = millis() - inicioCena;
  const bool aceso = (ms % (PISCA_ACESO + PISCA_APAGADO)) < (uint32_t)PISCA_ACESO;
  const bool apagaTudo = cena.piscar == PISCA_TUDO && !aceso;
  const bool apagaFundo = cena.piscar == PISCA_FUNDO && !aceso;
  const bool apagaTexto = cena.piscar == PISCA_TEXTO && !aceso;

  tela.fillSprite((apagaTudo || apagaFundo) ? TFT_BLACK : cor565(cena.corFundo));

  if (cena.temVideo && vidPronto && !apagaTudo) desenharVideo(ms);
  if (cena.temImagem && imgPronta && !apagaTudo) desenharImagem();

  if (!apagaTudo && !apagaTexto && totalLetras > 0) {
    const int larguraTexto = medirTexto();
    const int alturaTexto = (cena.fonteNormal ? 10 : 8) * cena.tamanho;
    int x = (TELA_L - larguraTexto) / 2;
    int y = (TELA_A - alturaTexto) / 2;
    const uint64_t andou = (uint64_t)ms * cena.velocidade / 1000;

    switch (cena.rolagem) {
      case PARADO:
        break;
      case ESQUERDA:
        x = TELA_L - (int)(andou % (larguraTexto + TELA_L));
        break;
      case DIREITA:
        x = -larguraTexto + (int)(andou % (larguraTexto + TELA_L));
        break;
      case CIMA:
        y = TELA_A - (int)(andou % (alturaTexto + TELA_A));
        break;
      case BAIXO:
        y = -alturaTexto + (int)(andou % (alturaTexto + TELA_A));
        break;
    }
    desenharTexto(x, y, cor565(cena.corTexto));
  }

  tela.pushSprite(0, 0);
}

// Tela da bateria (aparece ao segurar o botao BOOT)
bool mostrandoBateria = false;
uint32_t bateriaDesde = 0;
int bateriaMostrada = 0;

// Escreve um texto simples (sem acento) centralizado, com a fonte pixel.
void escrever(const char *texto, int y, int t, uint16_t cor) {
  const int n = strlen(texto);
  const int x0 = (TELA_L - n * 8 * t) / 2;
  for (int i = 0; i < n; i++) {
    const uint8_t letra = (uint8_t)texto[i];
    if (letra < 0x20) continue;
    const uint8_t *desenho = FONTE_PIXEL[letra - 0x20];
    for (int linha = 0; linha < 8; linha++) {
      const uint8_t bits = pgm_read_byte(&desenho[linha]);
      for (int col = 0; col < 8; col++) {
        if (bits & (0x80 >> col)) {
          tela.fillRect(x0 + (i * 8 + col) * t, y + linha * t, t, t, cor);
        }
      }
    }
  }
}

void desenharBateria() {
  const int carga = bateriaMostrada;
  const uint16_t cor = carga > 50 ? TFT_GREEN : carga > 20 ? TFT_YELLOW : TFT_RED;
  char numero[8];
  snprintf(numero, sizeof(numero), "%d%%", carga);

  tela.fillSprite(TFT_BLACK);
  escrever("BATERIA", 12, 2, TFT_WHITE);
  escrever(numero, 44, 5, cor);
  tela.drawRect(30, 104, 180, 20, TFT_WHITE);
  tela.fillRect(33, 107, 174 * carga / 100, 14, cor);
  tela.pushSprite(0, 0);
}

void aplicarLado() {
  tft.setRotation(invertido ? 3 : 1);  // os dois lados em paisagem
}

// "Desliga" a presilha: apaga a tela e dorme gastando quase nada.
// Um toque no mesmo botao acorda (ela reinicia e volta na ultima cena).
void desligar() {
  tela.fillSprite(TFT_BLACK);
  escrever("TCHAU!", 52, 4, TFT_WHITE);
  tela.pushSprite(0, 0);
  while (digitalRead(BOTAO_LADO) == LOW) delay(10);  // espera soltar o botao
  delay(400);

  NimBLEDevice::deinit(true);
  tft.writecommand(0x28);  // tela apagada
  tft.writecommand(0x10);  // tela em modo de sono
  digitalWrite(TFT_BL, LOW);  // luz da tela
  gpio_hold_en((gpio_num_t)TFT_BL);  // mantem a luz apagada enquanto dorme
  gpio_deep_sleep_hold_en();
  digitalWrite(PINO_LIGA_MEDICAO, LOW);

  esp_sleep_enable_ext0_wakeup((gpio_num_t)BOTAO_LADO, 0);
  esp_deep_sleep_start();
}

// Devolve true uma vez a cada aperto do botao.
bool apertou(int pino, bool &estavaApertado, uint32_t &ultimaVez) {
  const bool apertado = digitalRead(pino) == LOW;
  bool novoAperto = false;
  if (apertado && !estavaApertado && millis() - ultimaVez > 200) {
    novoAperto = true;
    ultimaVez = millis();
  }
  estavaApertado = apertado;
  return novoAperto;
}

void setup() {
  Serial.begin(115200);
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)TFT_BL);  // solta a luz da tela depois de acordar
  pinMode(BOTAO_CENA, INPUT_PULLUP);
  pinMode(BOTAO_LADO, INPUT);
  pinMode(PINO_LIGA_MEDICAO, OUTPUT);
  digitalWrite(PINO_LIGA_MEDICAO, HIGH);  // liga a medicao da bateria

  // Lembra o lado escolhido mesmo depois de desligar
  memoria.begin("presilha", false);
  invertido = memoria.getBool("invertido", false);

  tft.init();
  aplicarLado();
  tft.fillScreen(TFT_BLACK);

  tela.setColorDepth(16);
  if (tela.createSprite(TELA_L, TELA_A) == nullptr) {
    // Pouca memoria: tenta com menos cores
    tela.setColorDepth(8);
    tela.createSprite(TELA_L, TELA_A);
  }

  // Volta na ultima cena enviada pelo app; se nao houver, mostra o exemplo
  trava = xSemaphoreCreateMutex();
  LittleFS.begin(true);
  prepararCrc();
  carregarImagemSalva();
  if (abrirVideo()) soltarImagem();  // se houver video, o sticker nao e usado
  if (!carregarCenaSalva()) usarCena(CENAS[cenaAtual]);

  iniciarBluetooth();
}

void loop() {

  // Botao do lado: toque curto vira a tela; segurar 2 s desliga
  static uint32_t ladoDesde = 0;
  if (digitalRead(BOTAO_LADO) == LOW) {
    if (ladoDesde == 0) {
      ladoDesde = millis() | 1;
    } else if (millis() - ladoDesde > 2000) {
      desligar();  // nao volta daqui: ao acordar, a placa reinicia
    }
  } else if (ladoDesde != 0) {
    if (millis() - ladoDesde > 30) {
      invertido = !invertido;
      memoria.putBool("invertido", invertido);
      aplicarLado();
    }
    ladoDesde = 0;
  }
  // BOOT: toque curto troca a cena de exemplo; segurar 1 s mostra a bateria
  static uint32_t bootDesde = 0;
  static bool bootLongo = false;
  if (digitalRead(BOTAO_CENA) == LOW) {
    if (bootDesde == 0) {
      bootDesde = millis() | 1;
    } else if (!bootLongo && millis() - bootDesde > 1000) {
      bootLongo = true;
      bateriaMostrada = lerBateria();
      bateriaDesde = millis();
      mostrandoBateria = true;
    }
  } else if (bootDesde != 0) {
    if (!bootLongo && millis() - bootDesde > 30) {
      cenaAtual = (cenaAtual + 1) % TOTAL_CENAS;
      usarCena(CENAS[cenaAtual]);
    }
    bootDesde = 0;
    bootLongo = false;
  }

  if (chegouCena) {
    chegouCena = false;
    if (lerCenaJson(recebido, recebidoTam, true)) salvarCena(recebido, recebidoTam);
  }

  // Atualiza a carga da bateria para o app a cada 10 segundos
  static uint32_t ultimaBateria = 0;
  if (millis() - ultimaBateria > 10000 && canalBateria != nullptr) {
    ultimaBateria = millis();
    uint8_t carga = lerBateria();
    canalBateria->setValue(&carga, 1);
  }

  if (chegouVideo) {
    chegouVideo = false;
    xSemaphoreTake(trava, portMAX_DELAY);
    abrirVideo();
    xSemaphoreGive(trava);
  }

  if (chegouImagem) {
    chegouImagem = false;
    if (validarImagem()) {
      imgPronta = true;
      salvarImagem();
    }
  }

  const uint32_t comeco = millis();
  if (mostrandoBateria && millis() - bateriaDesde < 4000) {
    desenharBateria();
  } else {
    mostrandoBateria = false;
    xSemaphoreTake(trava, portMAX_DELAY);
    desenharCena();
    xSemaphoreGive(trava);
  }
  const uint32_t gasto = millis() - comeco;
  if (gasto < 33) delay(33 - gasto);  // cerca de 30 quadros por segundo
}
