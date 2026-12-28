import {
  ChangeDetectionStrategy,
  Component,
  HostListener,
  inject,
  signal,
} from '@angular/core';
import { Router } from '@angular/router';
import { LucideAngularModule } from 'lucide-angular';
import { TUTORIALS } from '../../data/tutorials-data';
import { isTutorialsHost, portfolioUrl } from '../../site';

interface NavLink {
  id: string;
  label: string;
  route?: string;
  href?: string; // endereço em outro domínio
}

@Component({
  selector: 'app-navbar',
  standalone: true,
  imports: [LucideAngularModule],
  changeDetection: ChangeDetectionStrategy.OnPush,
  templateUrl: './navbar.html',
})
export class NavbarComponent {
  private readonly router = inject(Router);

  readonly scrolled = signal(false);
  readonly menuOpen = signal(false);

  readonly navLinks: NavLink[] = isTutorialsHost
    ? [
        { id: 'tutoriais', label: 'Tutoriais', route: '/' },
        { id: 'portfolio', label: 'Portfólio', href: portfolioUrl },
      ]
    : [
        { id: 'projects', label: 'Projetos' },
        { id: 'hackathons', label: 'Hackathons' },
        { id: 'skills', label: 'Skills' },
        { id: 'gallery', label: 'Arte' },
        { id: 'artigos', label: 'Artigos', route: '/artigos' },
        // Só aparece quando houver tutorial publicado
        ...(TUTORIALS.length ? [{ id: 'tutoriais', label: 'Tutoriais', route: '/tutoriais' }] : []),
      ];

  @HostListener('window:scroll')
  onScroll(): void {
    this.scrolled.set(window.scrollY > 80);
  }

  toggleMenu(): void {
    this.menuOpen.update((v) => !v);
  }

  handleNavClick(link: NavLink): void {
    this.menuOpen.set(false);
    if (link.href) {
      window.location.href = link.href;
    } else if (link.route) {
      this.router.navigate([link.route]);
    } else {
      this.scrollTo(link.id);
    }
  }

  async scrollTo(id: string): Promise<void> {
    this.menuOpen.set(false);
    // As seções só existem na home; fora dela, volta para lá antes de rolar
    if (!document.getElementById(id)) {
      await this.router.navigate(['/']);
      await new Promise((resolve) => setTimeout(resolve));
    }
    document.getElementById(id)?.scrollIntoView({ behavior: 'smooth' });
  }
}
