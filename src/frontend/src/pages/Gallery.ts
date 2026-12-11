import { listGallery, submitFanArt } from '../services/api.ts';
import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountGallery(root: HTMLElement): Promise<void> {
  const grid = root.querySelector<HTMLElement>('[data-gallery-grid]');
  if (grid !== null) {
    try {
      const artworks = await listGallery();
      grid.replaceChildren();
      for (const artwork of artworks.filter((item) => item.status === 'APPROVED')) {
        const card = h(
          'article',
          'rounded border border-vb-border bg-vb-surface p-4',
        );
        card.append(
          h('h3', 'font-bold', artwork.title),
          h('p', 'mt-1 text-sm text-vb-muted', `by ${artwork.artistName}`),
          h(
            'p',
            'mt-1 text-xs uppercase text-vb-muted',
            artwork.isFeatured ? 'Featured - Fan art' : 'Fan art',
          ),
        );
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
  form?.addEventListener('submit', (event) => {
    event.preventDefault();
    void (async () => {
      if (status === null) {
        return;
      }
      const titleInput = form.querySelector<HTMLInputElement>('input[name="title"]');
      const artistInput =
        form.querySelector<HTMLInputElement>('input[name="artistName"]');
      const title = titleInput?.value.trim() ?? '';
      const artistName = artistInput?.value.trim() ?? '';
      if (title === '' || artistName === '') {
        status.textContent = 'Title and artist name are required.';
        return;
      }
      try {
        // TODO(upload): attach the selected file; the backend validates
        // magic bytes + size, then issues an Object Storage presigned URL.
        await submitFanArt({
          title,
          artistName,
          artistSocialUrl: '',
          category: 'FAN_ART',
        });
        status.textContent =
          'Submitted. Fan art stays hidden until the Owner approves it.';
        form.reset();
      } catch {
        status.textContent =
          'Submission failed (API offline or rejected). Try again later.';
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
    form.append(titleInput, artistInput, fileInput, submit, status);
    section.append(form);
    return section;
  },
  mount: mountGallery,
};
