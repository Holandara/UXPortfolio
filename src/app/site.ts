// O mesmo app atende o portfólio e o subdomínio de tutoriais (tutoriais.<domínio>).
// Em desenvolvimento, use http://tutoriais.localhost:4200
const PREFIX = 'tutoriais.';

export const isTutorialsHost = window.location.hostname.startsWith(PREFIX);

/** Endereço do portfólio visto a partir do subdomínio: tutoriais.site.com → site.com */
export const portfolioUrl = isTutorialsHost
  ? `${window.location.protocol}//${window.location.host.slice(PREFIX.length)}`
  : '/';

/** Raiz da área de tutoriais em cada domínio. */
export const tutorialsRoot = isTutorialsHost ? '/' : '/tutoriais';
