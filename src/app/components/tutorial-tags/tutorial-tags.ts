import { ChangeDetectionStrategy, Component, computed, input } from '@angular/core';
import { Tutorial } from '../../data/tutorials-data';

const DIFFICULTY_COLOR = {
  Fácil: 'bg-lemon-cream',
  Médio: 'bg-blueberry-milk',
  Avançado: 'bg-raspberry-rose',
} as const;

@Component({
  selector: 'app-tutorial-tags',
  standalone: true,
  changeDetection: ChangeDetectionStrategy.OnPush,
  template: `
    <ul class="list-none p-0 m-0 flex flex-wrap gap-2 text-xs text-[#1C1917]">
      <li class="px-2.5 py-1 rounded font-semibold" [class]="color()">
        <span class="sr-only">Dificuldade: </span>{{ tutorial().difficulty }}
      </li>
      @for (tag of tutorial().tags; track tag) {
        <li class="px-2.5 py-1 rounded border border-black/20">{{ tag }}</li>
      }
      @if (tutorial().draft) {
        <li class="px-2.5 py-1 rounded bg-dark text-white">Rascunho</li>
      }
    </ul>
  `,
})
export class TutorialTagsComponent {
  readonly tutorial = input.required<Tutorial>();
  readonly color = computed(() => DIFFICULTY_COLOR[this.tutorial().difficulty]);
}
