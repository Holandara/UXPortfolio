import type { Tutorial } from '../tutorials-data';

const IMAGES = '/images/tutoriais/presilha';
// Ao mudar um arquivo em downloads/presilha/firmware, gere de novo o presilha-firmware.zip
const DOWNLOADS = '/downloads/presilha';

export const PRESILHA: Tutorial = {
  slug: 'presilha-digital',
  title: 'Presilha digital com Bluetooth',
  summary:
    'Uma presilha de cabelo com tela que mostra o texto, a imagem ou o vídeo curto que você mandar pelo celular. Você não precisa saber programar: o código está pronto para baixar.',
  difficulty: 'Médio',
  tags: ['Eletrônica', 'ESP32', 'Bluetooth', 'Vestível', 'Sem solda', 'Código pronto'],
  cover: {
    src: `${IMAGES}/capa.jpg`,
    alt: 'Pessoa de perfil em um evento de tecnologia, com a presilha digital presa no cabelo e um texto passando na tela azul',
  },
  materials: [
    {
      name: 'Placa LILYGO T-Display ESP32',
      quantity: '1',
      note: 'Tela de 1,14 polegada. Não compre a T-Display-S3: ela é parecida, mas o código daqui não funciona nela.',
      url: 'https://meli.la/1RtBbNz',
      store: 'Mercado Livre',
      affiliate: true,
    },
    {
      name: 'Bateria LiPo de 3,7 V',
      quantity: '1',
      note: 'Cerca de 400 mAh, com proteção (PCM) e conector JST de 2 pinos e 1,25 mm.',
      url: 'https://meli.la/2RNSCZZ',
      store: 'Mercado Livre',
      affiliate: true,
    },
    {
      name: 'Presilha de metal, bico de pato ou jacaré',
      quantity: '1',
      url: 'https://meli.la/18vZck8',
      store: 'Mercado Livre',
      affiliate: true,
    },
    {
      name: 'Cabo USB-C de dados',
      quantity: '1',
      note: 'Alguns cabos só carregam. Precisa ser um que também passe dados.',
    },
    {
      name: 'Fita dupla face 3M de espuma',
      note: 'Evite a de silicone: ao descolar, ela pode arrancar peças da placa.',
    },
    { name: 'Super Bonder', note: 'Para colar a presilha na caixinha.' },
    { name: 'Fita isolante ou kapton', note: 'Para a placa e a bateria não encostarem no metal.' },
    {
      name: 'Caixinha impressa em 3D',
      optional: true,
      note: 'Protege a bateria. A placa mede cerca de 52 × 25 mm.',
    },
    { name: 'Pingente para enfeitar', optional: true },
  ],
  steps: [
    {
      title: 'Entenda como funciona',
      text: 'A placa é um computador bem pequeno que já vem com tela e Bluetooth. Primeiro você grava nela um programa pronto. Depois, é só usar um site no celular para escolher o que aparece na tela.\n\nCada tela que você monta se chama cena. A presilha guarda a última cena, mesmo depois de desligada.',
      image: {
        src: `${IMAGES}/como-funciona.svg`,
        alt: 'Diagrama: no celular você monta a cena, ela vai por Bluetooth e fica salva na presilha',
      },
    },
    {
      title: 'Conheça e teste a placa',
      text: 'Deixe a bateria de lado por enquanto. Nesta etapa a placa usa só a energia do cabo.',
      image: {
        src: `${IMAGES}/placa-frente.svg`,
        alt: 'Frente da placa em pé, com a entrada USB-C embaixo. À esquerda dela fica o botão BOOT, à direita o botão de virar a tela, e na lateral direita o reset.',
      },
      items: [
        'Encaixe o cabo USB-C na placa e a outra ponta no computador.',
        'Veja se a tela acende. Placas novas costumam mostrar uma demonstração de fábrica.',
        'Se nada acender, troque o cabo e tente outra entrada USB.',
      ],
      done: 'A tela acende quando a placa está ligada no computador.',
    },
    {
      title: 'Instale o programa que grava a placa',
      text: 'Você vai usar o VS Code, um editor de código gratuito, com uma extensão chamada PlatformIO. É ela que envia o programa para a placa.',
      links: [
        { label: 'Baixar o VS Code', url: 'https://code.visualstudio.com/' },
        {
          label: 'Ver a extensão PlatformIO',
          url: 'https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide',
        },
      ],
      items: [
        'Baixe e instale o VS Code.',
        'Abra o VS Code e clique no ícone de quadradinhos na barra da esquerda (Extensions).',
        'Pesquise por "PlatformIO IDE" e clique em Install.',
        'Espere a instalação acabar e reinicie o VS Code se ele pedir.',
      ],
      done: 'O ícone de uma cabecinha de alienígena aparece na barra da esquerda do VS Code.',
    },
    {
      title: 'Baixe o código da placa',
      text: 'O arquivo ZIP já tem tudo na estrutura certa. Os arquivos separados estão aqui só para quem quiser ler ou mudar alguma coisa.',
      links: [
        {
          label: 'Baixar o código completo (ZIP)',
          url: `${DOWNLOADS}/presilha-firmware.zip`,
          download: true,
        },
      ],
      items: [
        'Clique no botão para baixar o ZIP.',
        'No Windows, clique no arquivo com o botão direito e escolha "Extrair tudo". No Mac, clique duas vezes nele.',
        'Guarde a pasta "firmware" em um lugar fácil de achar, como Documentos.',
      ],
      files: [
        {
          url: `${DOWNLOADS}/firmware/platformio.ini`,
          description: 'Diz qual é a placa e quais bibliotecas baixar.',
        },
        {
          url: `${DOWNLOADS}/firmware/partitions.csv`,
          description: 'Divide a memória da placa entre o programa e as cenas.',
        },
        {
          url: `${DOWNLOADS}/firmware/src/main.cpp`,
          description: 'O programa principal: tela, Bluetooth, botões e bateria. Fica na pasta src.',
        },
        {
          url: `${DOWNLOADS}/firmware/src/fonte_pixel.h`,
          description: 'Desenho das letras em estilo pixel. Fica na pasta src.',
        },
        {
          url: `${DOWNLOADS}/firmware/src/fonte_normal.h`,
          description: 'Desenho das letras normais. Fica na pasta src.',
        },
      ],
      done: 'Dentro da pasta "firmware" você vê o arquivo platformio.ini e a pasta src.',
    },
    {
      title: 'Abra o código no VS Code',
      items: [
        'No VS Code, abra o menu File e clique em Open Folder.',
        'Escolha a pasta "firmware". Abra ela mesma, e não a pasta de fora.',
        'Se ele perguntar se você confia nos autores, clique em Yes.',
        'Espere o PlatformIO baixar o que falta. Na primeira vez, isso leva de 5 a 15 minutos.',
      ],
      tip: 'Se aparecer "Could not load boards list" durante o download, feche o aviso e continue esperando.',
      done: 'Aparece a mensagem "Project has been successfully updated!".',
    },
    {
      title: 'Grave o programa na placa',
      items: [
        'Ligue a placa no computador pelo cabo USB-C, ainda sem a bateria.',
        'Na barra de baixo do VS Code, clique na setinha para a direita (Upload).',
        'Espere alguns minutos, sem tirar o cabo.',
      ],
      tip: 'Se aparecer "Connecting..." e não sair disso, segure o botão BOOT da placa e solte quando a porcentagem começar a subir. Se o Windows não reconhecer a placa, instale o driver pelo botão acima.',
      links: [
        {
          label: 'Baixar o driver para Windows',
          url: 'https://www.wch-ic.com/downloads/CH343SER_EXE.html',
        },
      ],
      done: 'O VS Code mostra SUCCESS e o texto "OLÁ, EVENTO!" passa na tela da placa.',
    },
    {
      title: 'Teste os botões',
      text: 'Use o desenho da frente da placa, no passo 2, para achar cada botão.',
      items: [
        'Toque no BOOT para trocar entre as cenas de exemplo.',
        'Segure o BOOT por 1 segundo para ver a carga da bateria.',
        'Toque no botão de virar para deixar a tela de cabeça para baixo. Isso serve para usar a presilha dos dois lados da cabeça.',
        'Segure o botão de virar por 2 segundos para desligar. Um toque nele liga de novo.',
      ],
      done: 'A cena muda, a tela vira e a placa desliga mostrando "TCHAU!".',
    },
    {
      title: 'Ligue a bateria',
      warning:
        'Bateria ligada ao contrário pode queimar a placa. A cor dos fios no conector muda de um fabricante para outro, então confira antes de encaixar, mesmo que o conector sirva. Se ficar em dúvida, peça ajuda a quem tenha um multímetro.',
      image: {
        src: `${IMAGES}/ligar-bateria.svg`,
        alt: 'Traseira da placa em pé, com a entrada USB-C embaixo e o botão de reset na lateral esquerda. No conector branco, o fio preto fica do lado do reset e o vermelho do lado oposto.',
      },
      items: [
        'Tire o cabo USB e vire a placa de costas, com a entrada USB-C para baixo.',
        'Ache o conector branco de 2 pinos, logo acima da entrada USB-C.',
        'Aproxime o conector da bateria, sem encaixar, e compare as cores com o desenho e com as marcas da sua placa.',
        'Se as cores estiverem certas, encaixe até o fim, com cuidado. Se estiverem trocadas, não encaixe.',
        'Ligue o cabo USB-C para carregar. Uma bateria de 400 mAh leva de 1 a 2 horas.',
      ],
      tip: 'Para ver a carga de verdade, tire o cabo e segure o BOOT por 1 segundo. Com o cabo ligado, o número fica sempre perto de 100%.',
      done: 'A tela continua acesa depois que você tira o cabo USB.',
    },
    {
      title: 'Conecte o celular',
      text: 'O site que controla a presilha já está pronto e no ar. No Android e no computador, abra no Chrome. No iPhone, use o app gratuito Bluefy, porque o Safari não deixa sites usarem Bluetooth.',
      links: [
        { label: 'Abrir o site da presilha', url: 'https://presilha.netlify.app/' },
        { label: 'Bluefy para iPhone', url: 'https://apps.apple.com/br/app/id1492822055' },
      ],
      items: [
        'Ligue o Bluetooth do celular e deixe a presilha ligada por perto.',
        'Abra o site. No iPhone, copie presilha.netlify.app e abra dentro do Bluefy.',
        'Toque em CONECTAR e escolha "Presilha" na lista.',
        'Escreva seu texto, escolha as cores e toque em ENVIAR.',
      ],
      tip: 'Dá para usar texto de até 80 letras, uma imagem ou os primeiros 5 segundos de um vídeo. Emojis no texto não funcionam: eles viram "?".',
      done: 'A sua cena aparece na tela da presilha.',
    },
    {
      title: 'Tenha a sua própria versão do aplicativo',
      optional: true,
      text: 'Pode pular este passo: o site acima já faz tudo. Ele é para quem quer mudar o visual ou ter um app instalado no Android.\n\nPara mexer no site, baixe o código no GitHub. Para ter um app, entregue o texto abaixo a uma IA que escreve código. Ele explica como conversar com a presilha e pede um app em Flutter.',
      links: [
        { label: 'Ver o código no GitHub', url: 'https://github.com/Holandara/presilha' },
        {
          label: 'Baixar o código do site (ZIP)',
          url: 'https://github.com/Holandara/presilha/archive/refs/heads/main.zip',
        },
      ],
      files: [
        {
          url: `${DOWNLOADS}/pedido-app-flutter.txt`,
          description: 'Texto pronto para copiar e colar em uma IA.',
        },
      ],
    },
    {
      title: 'Monte a presilha',
      image: {
        src: `${IMAGES}/montagem.svg`,
        alt: 'Camadas da montagem, de cima para baixo: placa, fita 3M de espuma, bateria, caixinha opcional, Super Bonder e presilha',
      },
      items: [
        'Desligue a presilha segurando o botão de virar por 2 segundos.',
        'Cole a presilha de metal no fundo da caixinha com pouco Super Bonder e espere secar.',
        'Acomode a bateria na caixinha, sem dobrar nem apertar os fios.',
        'Use a fita 3M de espuma para prender a placa por cima, com a tela para fora.',
        'Confira se a entrada USB-C e os botões ficaram livres.',
        'Se quiser, prenda um pingente em um dos furinhos do canto.',
      ],
      tip: 'Sem caixinha, cubra a bateria e as costas da placa com fita isolante ou kapton e prenda tudo na presilha com a fita de espuma. O metal não pode encostar na placa.',
      warning:
        'Não fure, não dobre e não amasse a bateria, e não passe Super Bonder nela. Se ela estufar ou esquentar, pare de usar.',
      done: 'A presilha fica firme no cabelo e você alcança os botões e a entrada USB-C.',
    },
    {
      title: 'Use no seu evento',
      items: [
        'Carregue a bateria na véspera. A estimativa é de 3 a 4 horas de uso com 400 mAh.',
        'Monte as cenas em casa e toque em SALVAR para deixar tudo pronto no celular.',
        'Leve o cabo USB-C e um carregador portátil.',
        'No fim, segure o botão de virar por 2 segundos para desligar.',
      ],
      tip: 'Se for guardar a presilha por muito tempo, desencaixe a bateria.',
    },
  ],
  problems: [
    {
      problem: 'A gravação falha ou para no meio',
      solution:
        'Tire a bateria, troque o cabo e use uma entrada USB direto no computador, sem adaptador. Feche outros programas que usem a placa, como o Arduino IDE, e tente de novo segurando o BOOT.',
    },
    {
      problem: 'A tela ficou preta depois de gravar',
      solution: 'A gravação ficou pela metade. Grave de novo até aparecer SUCCESS.',
    },
    {
      problem: 'O celular não encontra a presilha',
      solution:
        'Veja se a tela está acesa, se o Bluetooth está ligado e se não há outro celular conectado, porque ela aceita um por vez. No iPhone, abra o site no Bluefy.',
    },
    {
      problem: 'Aparece "Vídeo pesado demais"',
      solution: 'Diminua o vídeo na prévia. Quanto menos tela ele ocupa, mais leve fica.',
    },
    {
      problem: 'A placa reinicia quando toca um vídeo',
      solution: 'Pode ser falta de memória. Tente com o vídeo menor na prévia.',
    },
    {
      problem: 'A imagem ficou de cabeça para baixo',
      solution: 'Toque no botão de virar ou escolha VIRADO em "Lado da cabeça", no site.',
    },
  ],
};
