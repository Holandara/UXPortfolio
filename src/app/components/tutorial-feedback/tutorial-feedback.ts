import { DatePipe } from '@angular/common';
import { ChangeDetectionStrategy, Component, inject, input, OnInit, signal } from '@angular/core';
import { FormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';
import { LucideAngularModule } from 'lucide-angular';
import { Comment, SanityService } from '../../services/sanity.service';

/** Curtidas e comentários de um tutorial, guardados no Sanity como os dos artigos. */
@Component({
  selector: 'app-tutorial-feedback',
  standalone: true,
  changeDetection: ChangeDetectionStrategy.OnPush,
  imports: [DatePipe, LucideAngularModule, ReactiveFormsModule],
  templateUrl: './tutorial-feedback.html',
})
export class TutorialFeedbackComponent implements OnInit {
  private readonly sanity = inject(SanityService);

  readonly slug = input.required<string>();

  readonly likes = signal(0);
  readonly liked = signal(false);
  readonly likeFailed = signal(false);
  readonly comments = signal<Comment[]>([]);
  readonly commentStatus = signal<'idle' | 'sending' | 'sent' | 'failed'>('idle');

  readonly form = inject(FormBuilder).nonNullable.group({
    name: ['', [Validators.required, Validators.minLength(2), Validators.maxLength(100)]],
    content: ['', [Validators.required, Validators.minLength(5), Validators.maxLength(1000)]],
  });

  ngOnInit(): void {
    this.liked.set(!!localStorage.getItem(this.likedKey));
    // Se a leitura falhar, a página continua útil: só não mostra números nem comentários.
    this.sanity.getTutorialLikes(this.slug()).subscribe({
      next: (likes) => this.likes.update((added) => added + likes),
      error: () => {},
    });
    this.sanity.getComments(this.commentsSlug).subscribe({
      next: (comments) => this.comments.set(comments),
      error: () => {},
    });
  }

  like(): void {
    if (this.liked()) return;
    this.liked.set(true);
    this.likeFailed.set(false);
    this.likes.update((n) => n + 1);

    this.sanity.likeTutorial(this.slug()).subscribe({
      next: () => localStorage.setItem(this.likedKey, '1'),
      error: () => {
        this.liked.set(false);
        this.likeFailed.set(true);
        this.likes.update((n) => n - 1);
      },
    });
  }

  submit(): void {
    if (this.form.invalid || this.commentStatus() === 'sending') return;
    this.commentStatus.set('sending');
    const { name, content } = this.form.getRawValue();

    this.sanity.submitComment(this.commentsSlug, name.trim(), content.trim()).subscribe({
      next: () => this.commentStatus.set('sent'),
      error: () => this.commentStatus.set('failed'),
    });
  }

  private get likedKey(): string {
    return `liked_tutorial_${this.slug()}`;
  }

  /** O prefixo separa, no Sanity, os comentários de tutoriais dos de artigos. */
  private get commentsSlug(): string {
    return `tutoriais/${this.slug()}`;
  }
}
