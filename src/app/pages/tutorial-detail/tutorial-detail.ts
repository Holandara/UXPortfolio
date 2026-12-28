import { ChangeDetectionStrategy, Component, inject } from '@angular/core';
import { DomSanitizer, SafeResourceUrl, Title } from '@angular/platform-browser';
import { ActivatedRoute, RouterLink } from '@angular/router';
import { LucideAngularModule } from 'lucide-angular';
import { CodeFileComponent } from '../../components/code-file/code-file';
import { TutorialFeedbackComponent } from '../../components/tutorial-feedback/tutorial-feedback';
import { TutorialTagsComponent } from '../../components/tutorial-tags/tutorial-tags';
import { TUTORIALS } from '../../data/tutorials-data';
import { tutorialsRoot } from '../../site';

@Component({
  selector: 'app-tutorial-detail',
  standalone: true,
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [RouterLink, LucideAngularModule, CodeFileComponent, TutorialFeedbackComponent, TutorialTagsComponent],
  templateUrl: './tutorial-detail.html',
})
export class TutorialDetailPageComponent {
  private readonly sanitizer = inject(DomSanitizer);
  private readonly slug = inject(ActivatedRoute).snapshot.paramMap.get('slug');

  readonly root = tutorialsRoot;
  readonly tutorial = TUTORIALS.find((t) => t.slug === this.slug);
  readonly hasAffiliateLinks = !!this.tutorial?.materials.some((m) => m.url && m.affiliate);
  readonly videoFile = this.getVideoFile();
  readonly youtubeUrl = this.getYoutubeUrl();

  constructor() {
    inject(Title).setTitle(`${this.tutorial?.title ?? 'Tutorial não encontrado'} | Sara Holanda`);
    window.scrollTo(0, 0);
  }

  private getVideoFile(): string | null {
    const video = this.tutorial?.video;
    return video && 'src' in video ? video.src : null;
  }

  private getYoutubeUrl(): SafeResourceUrl | null {
    const video = this.tutorial?.video;
    if (!video || !('youtubeId' in video)) return null;
    return this.sanitizer.bypassSecurityTrustResourceUrl(
      `https://www.youtube-nocookie.com/embed/${encodeURIComponent(video.youtubeId)}`,
    );
  }
}
