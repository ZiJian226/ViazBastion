import { listCommissions } from '../services/api.ts';
import { validTiktokUrls } from '../services/tiktok.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountCommissions(root: HTMLElement): Promise<void> {
  const list = root.querySelector<HTMLElement>('[data-commissions-list]');
  if (list === null) {
    return;
  }
  try {
    const commissions = await listCommissions();
    list.replaceChildren();
    for (const commission of commissions) {
      const card = h('article', 'rounded border border-vb-border bg-vb-surface p-5');
      card.append(
        h(
          'h3',
          'font-bold',
          commission.category === 'VOICE_ACTING' ? 'Voice acting' : 'Illustration & art',
        ),
        h(
          'p',
          'mt-1 text-sm font-semibold',
          commission.isOpen ? 'Open for commissions' : 'Currently closed',
        ),
        h('p', 'mt-2 whitespace-pre-line text-sm text-vb-muted', commission.description),
      );
      const shows = validTiktokUrls(commission.showcaseTiktokUrls);
      if (shows.length > 0) {
        const showList = h('ul', 'mt-3 list-disc space-y-1 pl-5', '');
        for (const url of shows) {
          const anchor = link(url, 'Showcase reel', 'text-sm text-vb-accent underline');
          anchor.target = '_blank';
          anchor.rel = 'noopener noreferrer';
          const item = h('li', '');
          item.append(anchor);
          showList.append(item);
        }
        card.append(showList);
      }
      list.append(card);
    }
    if (list.childElementCount === 0) {
      list.append(h('p', 'text-vb-muted', 'No commission showcases yet.'));
    }
  } catch {
    list.replaceChildren(
      h('p', 'text-vb-muted', 'Commissions unavailable (API offline).'),
    );
  }
}

export const commissionsPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Commissions'),
      h(
        'p',
        'mt-3 text-vb-muted',
        'Voice acting and illustration showcases from Staff, loaded from the API.',
      ),
    );
    const list = h('div', 'mt-8 grid gap-4 md:grid-cols-2', 'Loading commissions...');
    list.setAttribute('data-commissions-list', '');
    section.append(list);
    return section;
  },
  mount: mountCommissions,
};
