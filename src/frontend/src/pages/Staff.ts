import { getRoster } from '../services/api.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountStaff(root: HTMLElement): Promise<void> {
  const grid = root.querySelector<HTMLElement>('[data-roster-grid]');
  if (grid === null) {
    return;
  }
  try {
    const roster = await getRoster();
    grid.replaceChildren();
    const sorted = [...roster].sort((a, b) => a.displayOrder - b.displayOrder);
    for (const member of sorted) {
      const card = h(
        'article',
        member.organizationRole === 'OWNER'
          ? 'rounded border-2 border-vb-accent bg-vb-surface p-5'
          : 'rounded border border-vb-border bg-vb-surface p-5',
      );
      card.append(
        h('h2', 'text-lg font-bold', member.displayName),
        h(
          'p',
          'mt-1 text-xs font-semibold uppercase tracking-wide text-vb-muted',
          `${member.organizationRole} - ${member.specialty}`,
        ),
        h('p', 'mt-3 line-clamp-3 text-sm text-vb-muted', member.bio),
        link(
          `/staff/${encodeURIComponent(member.slug)}`,
          'View profile',
          'mt-4 inline-block text-sm font-bold text-vb-accent',
        ),
      );
      grid.append(card);
    }
    if (grid.childElementCount === 0) {
      grid.append(h('p', 'text-vb-muted', 'No staff profiles yet.'));
    }
  } catch {
    grid.replaceChildren(
      h('p', 'text-vb-muted', 'Staff directory unavailable (API offline).'),
    );
  }
}

export const staffPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Staff'),
      h(
        'p',
        'mt-3 text-vb-muted',
        'The Owner and Staff team. The Owner profile is highlighted.',
      ),
    );
    const grid = h(
      'div',
      'mt-8 grid gap-4 sm:grid-cols-2 lg:grid-cols-3',
      'Loading staff directory...',
    );
    grid.setAttribute('data-roster-grid', '');
    section.append(grid);
    return section;
  },
  mount: mountStaff,
};
