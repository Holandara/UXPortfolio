import { ChangeDetectionStrategy, Component } from '@angular/core';
import { RouterLink } from '@angular/router';
import { LucideAngularModule } from 'lucide-angular';
import { TutorialTagsComponent } from '../../components/tutorial-tags/tutorial-tags';
import { TUTORIALS } from '../../data/tutorials-data';
import { tutorialsRoot } from '../../site';

@Component({
  selector: 'app-tutorials',
  standalone: true,
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [RouterLink, LucideAngularModule, TutorialTagsComponent],
  templateUrl: './tutorials.html',
})
export class TutorialsPageComponent {
  readonly tutorials = TUTORIALS;
  readonly root = tutorialsRoot;

  constructor() {
    window.scrollTo(0, 0);
  }
}
