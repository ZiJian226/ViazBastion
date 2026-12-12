import { ApiError, listGallery, submitFanArt } from '../services/api.ts';
import { isValidTiktokUrl } from '../services/tiktok.ts';
import { readFanArtFile } from '../services/file.ts';
import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountGallery(root: HTMLElement): Promise<void> {
  const grid = root.querySelector<HTMLElement>('[data-gallery-grid]');
  if (grid !== null) {
    try {
      const artworks = await listGallery();
      grid.replaceChildren();
      for (const artwork of artworks) {
        const isFeatured = artwork.isFeatured;
        const card = h(
          'article',
          isFeatured
            ? 'rounded border-2 border-vb-accent bg-vb-surface p-4'
            : 'rounded border border-vb-border bg-vb-surface p-4',
        );
        card.append(
          h('h3', 'font-bold', artwork.title),
          h('p', 'mt-1 text-sm text-vb-muted', `by ${artwork.artistName}`),
          h(
            'p',
            'mt-1 text-xs uppercase',
            artwork.category === 'MODEL_REF' ? 'Model reference' : 'Fan art',
          ),
        );
        if (isFeatured) {
          card.append(h('p', 'mt-2 text-xs font-bold uppercase tracking-wide text-vb-accent', 'Featured'));
        }
        grid.append(card);
      }
      if (grid.childElementCount === 0) {
        grid.append(h('p', 'text-vb-muted', 'No approved artworks yet.'));
      }
    } catch {
      grid.replaceChildren(
        h('p', 'text-vb-muted', 'Gallery unavailable (API offline).'),
      );
    }
  }

  const form = root.querySelector<HTMLFormElement>('[data-fanart-form]');
  const status = root.querySelector<HTMLElement>('[data-fanart-status]');
  if (form === null || status === null) {
    return;
  }
  form.addEventListener('submit', (event) => {
    event.preventDefault();
    void (async () => {
      const titleInput = form.querySelector<HTMLInputElement>('input[name="title"]');
      const artistInput =
        form.querySelector<HTMLInputElement>('input[name="artistName"]');
      const socialInput = form.querySelector<HTMLInputElement>('input[name="artistSocialUrl"]');
      const fileInput = form.querySelector<HTMLInputElement>('input[name="artworkFile"]');
      const title = (titleInput?.value ?? '').trim();
      const artistName = (artistInput?.value ?? '').trim();
      const artistSocialUrl = (socialInput?.value ?? '').trim();
      if (title === '' || artistName === '') {
        status.textContent = 'Title and artist name are required.';
        return;
      }
      if (artistSocialUrl !== '' && !isValidTiktokUrl(artistSocialUrl)) {
        status.textContent = 'Artist social link must be a valid TikTok URL.';
        return;
      }
      const file = fileInput?.files?.[0] ?? null;
      if (file === null) {
        status.textContent = 'Please choose an artwork file.';
        return;
      }
      try {
        const { imageData, mimeType } = await readFanArtFile(file);
        const response = await submitFanArt({
          title,
          artistName,
          artistSocialUrl,
          imageData,
          mimeType,
        });
        status.textContent =
          `Submitted. ${response.message !== '' ? response.message : 'fan art submitted'}. Your artwork is PENDING moderation; it stays hidden until the Owner approves it.`;
        form.reset();
      } catch (error) {
        if (error instanceof ApiError) {
          status.textContent = `Submission failed: ${error.message}`;
        } else {
          status.textContent =
            'Submission failed (API offline or rejected). Try again later.';
        }
      }
    })();
  });
}

export const galleryPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Gallery'),
      h(
        'p',
        'mt-3 text-vb-muted',
        'Official model references and curated fan art, loaded from the API.',
      ),
    );

    const grid = h(
      'div',
      'mt-8 grid gap-4 sm:grid-cols-2 lg:grid-cols-3',
      'Loading gallery...',
    );
    grid.setAttribute('data-gallery-grid', '');
    section.append(grid);

    section.append(h('h2', 'mt-12 text-2xl font-bold', 'Submit fan art'));
    const form = h('form', 'mt-4 max-w-xl space-y-4', '');
    form.setAttribute('data-fanart-form', '');
    const titleInput = h('input', 'w-full rounded border border-vb-border bg-vb-surface px-3 py-2');
    titleInput.name = 'title';
    titleInput.placeholder = 'Artwork title';
    titleInput.required = true;
    const artistInput = h(
      'input',
      'w-full rounded border border-vb-border bg-vb-surface px-3 py-2',
    );
    artistInput.name = 'artistName';
    artistInput.placeholder = 'Artist name';
    artistInput.required = true;
    const socialInput = h(
      'input',
      'w-full rounded border border-vb-border bg-vb-surface px-3 py-2',
    );
    socialInput.name = 'artistSocialUrl';
    socialInput.placeholder = 'Artist TikTok link (optional)';
    const fileInput = h('input', 'block text-sm text-vb-muted');
    fileInput.type = 'file';
    fileInput.name = 'artworkFile';
    fileInput.accept = 'image/jpeg,image/png,image/webp,image/gif';
    const submit = h(
      'button',
      'rounded bg-vb-accent px-5 py-2 font-bold text-white',
      'Submit for approval',
    );
    submit.type = 'submit';
    const status = h('p', 'text-sm text-vb-muted', '');
    status.setAttribute('data-fanart-status', '');
    form.append(titleInput, artistInput, socialInput, fileInput, submit, status);
    section.append(form);
    return section;
  },
  mount: mountGallery,
};
