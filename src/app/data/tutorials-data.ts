import { isDevMode } from '@angular/core';
import { PRESILHA } from './tutorials/presilha';

// ─────────────────────────────────────────────────────────────────────────────
// Interfaces
// ─────────────────────────────────────────────────────────────────────────────

export interface TutorialImage {
  src: string; // caminho a partir da raiz, ex.: '/images/tutoriais/luminaria/capa.jpg'
  alt: string;
}

export interface TutorialMaterial {
  name: string;
  quantity?: string;
  note?: string;
  optional?: boolean;
  url?: string; // link de compra
  store?: string; // nome da loja exibido no botão
  affiliate?: boolean; // true mostra o aviso de link de afiliado na página
}

export interface TutorialLink {
  label: string;
  url: string;
  download?: boolean; // true para baixar um arquivo deste site em vez de abrir
}

export interface TutorialFile {
  url: string; // arquivo de texto em public/, ex.: '/downloads/presilha/firmware/platformio.ini'
  description: string;
}

export interface TutorialStep {
  title: string;
  optional?: boolean;
  text?: string; // use \n para quebrar linha
  image?: TutorialImage; // foto ou diagrama
  items?: string[]; // instruções numeradas
  links?: TutorialLink[]; // botões
  files?: TutorialFile[]; // código para baixar, copiar ou ler na página
  warning?: string;
  tip?: string;
  done?: string; // como a pessoa sabe que o passo deu certo
}

export type TutorialVideo = { title: string; vertical?: boolean } & (
  | { youtubeId: string } // o código depois de "v=" ou de "/shorts/"
  | { src: string } // arquivo .mp4
);

export interface Tutorial {
  slug: string; // vira o endereço: tutoriais.site.com/<slug>
  title: string;
  summary: string;
  difficulty: 'Fácil' | 'Médio' | 'Avançado';
  tags: string[];
  cover?: TutorialImage;
  video?: TutorialVideo;
  materials: TutorialMaterial[];
  steps: TutorialStep[];
  problems?: { problem: string; solution: string }[];
  draft?: boolean; // rascunho: aparece só no ng serve, nunca nas páginas publicadas
}

// ─────────────────────────────────────────────────────────────────────────────
// Data: cada tutorial fica em seu próprio arquivo, na pasta tutorials/
// ─────────────────────────────────────────────────────────────────────────────

const ALL_TUTORIALS: Tutorial[] = [PRESILHA];

export const TUTORIALS = ALL_TUTORIALS.filter((t) => !t.draft || isDevMode());
