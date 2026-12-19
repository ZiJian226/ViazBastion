import { listCommissions } from '../services/api.ts';
import { validTiktokUrls } from '../services/tiktok.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';
import type { Commission } from '../services/api.ts';

function renderCommissionCard(commission: Commission): HTMLElement {
  const card = h('article', 'rounded border border-vb-border bg-vb-surface p-5');
  const heading = h(
    'h3',
    'font-bold',
    commission.category === 'VOICE_ACTING' ? 'Voice acting' : 'Illustration & art',
  );
  card.append(heading);
  card.append(
    h(
      'p',
      'mt-1 text-sm font-semibold',
      commission.isOpen ? 'Open for commissions' : 'Currently closed',
    ),
  );
  card.append(h('p', 'mt-2 whitespace-pre-line text-sm text-vb-muted', commission.description));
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
  return card;
}

async function mountCommissions(root: HTMLElement): Promise<void> {
  const list = root.querySelector<HTMLElement>('[data-commissions-list]');
  if (list === null) {
    return;
  }
  try {
    const commissions = await listCommissions();
    list.replaceChildren();
    const sections: { heading: string; items: readonly Commission[] }[] = [
      {
        heading: 'Voice acting',
        items: commissions.filter((item) => item.category === 'VOICE_ACTING'),
      },
      {
        heading: 'Illustration & art',
        items: commissions.filter((item) => item.category === 'ART'),
      },
    ];
    for (const section of sections) {
      const sectionHeading = h('h2', 'mt-8 text-xl font-bold', section.heading);
      list.append(sectionHeading);
      for (const commission of section.items) {
        list.append(renderCommissionCard(commission));
      }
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
        'Voice acting and illustration showcases from Personnel, loaded from the API.',
      ),
    );
    const list = h('div', 'mt-8 grid gap-4 md:grid-cols-2', 'Loading commissions...');
    list.setAttribute('data-commissions-list', '');
    section.append(list);
    return section;
  },
  mount: mountCommissions,
};
