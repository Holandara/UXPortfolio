import { HttpClient } from '@angular/common/http';
import { ChangeDetectionStrategy, Component, computed, inject, input, signal } from '@angular/core';
import { LucideAngularModule } from 'lucide-angular';
import { firstValueFrom } from 'rxjs';
import { TutorialFile } from '../../data/tutorials-data';

/** Arquivo de texto que a pessoa pode baixar, copiar ou ler na página. */
@Component({
  selector: 'app-code-file',
  standalone: true,
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [LucideAngularModule],
  templateUrl: './code-file.html',
})
export class CodeFileComponent {
  private readonly http = inject(HttpClient);

  readonly file = input.required<TutorialFile>();
  readonly fileName = computed(() => this.file().url.split('/').pop() ?? '');
  readonly code = signal<string | null>(null);
  readonly open = signal(false);
  readonly status = signal('');

  async toggle(): Promise<void> {
    if (this.open()) {
      this.open.set(false);
      return;
    }
    try {
      await this.load();
      this.open.set(true);
      this.status.set('');
    } catch {
      this.status.set('Não foi possível abrir. Use o botão Baixar.');
    }
  }

  async copy(): Promise<void> {
    try {
      await navigator.clipboard.writeText(await this.load());
      this.status.set('Copiado!');
      setTimeout(() => this.status.set(''), 2500);
    } catch {
      this.status.set('Não foi possível copiar. Use o botão Baixar.');
    }
  }

  private async load(): Promise<string> {
    const code =
      this.code() ??
      (await firstValueFrom(this.http.get(this.file().url, { responseType: 'text' })));
    this.code.set(code);
    return code;
  }
}
