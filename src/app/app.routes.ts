import { Routes } from '@angular/router';
import { isTutorialsHost } from './site';

const tutorialRoutes: Routes = [
  {
    path: '',
    pathMatch: 'full',
    title: 'Tutoriais | Sara Holanda',
    loadComponent: () =>
      import('./pages/tutorials/tutorials').then((m) => m.TutorialsPageComponent),
  },
  {
    path: ':slug',
    loadComponent: () =>
      import('./pages/tutorial-detail/tutorial-detail').then((m) => m.TutorialDetailPageComponent),
  },
];

const portfolioRoutes: Routes = [
  {
    path: '',
    pathMatch: 'full',
    title: 'Sara Holanda — UX/UI Designer',
    loadComponent: () =>
      import('./pages/home/home').then((m) => m.HomeComponent),
  },
  {
    path: 'artigos',
    title: 'Artigos | Sara Holanda',
    loadComponent: () =>
      import('./pages/articles/articles').then((m) => m.ArticlesPageComponent),
  },
  {
    path: 'artigos/:slug',
    title: 'Artigos | Sara Holanda',
    loadComponent: () =>
      import('./pages/article-detail/article-detail').then((m) => m.ArticleDetailPageComponent),
  },
  {
    path: 'aurora',
    title: 'Aurora | Sara Holanda',
    loadComponent: () =>
      import('./pages/aurora/aurora').then((m) => m.AuroraPageComponent),
  },
  {
    path: 'coffee-app',
    title: 'Coffee App | Sara Holanda',
    loadComponent: () =>
      import('./pages/coffee-app/coffee-app').then((m) => m.CoffeeAppPageComponent),
  },
  { path: 'tutoriais', children: tutorialRoutes },
  { path: '**', redirectTo: '' },
];

export const routes: Routes = isTutorialsHost
  ? [...tutorialRoutes, { path: '**', redirectTo: '' }]
  : portfolioRoutes;
