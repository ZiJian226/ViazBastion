import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

/**
 * Dashboard placeholder (FR-2). Role-gated management UI lands here:
 * Owner master dashboard (registrations, profiles, fan-art moderation,
 * site settings) and Staff self-management. Excluded from BottomBar.
 */
export const dashboardPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Dashboard'),
      h(
        'p',
        'mt-3 text-vb-muted',
        'Placeholder for the Owner and Staff dashboards. Management modules are wired to the typed API client in `src/services/api.ts`.',
      ),
    );
    const cards = h('div', 'mt-8 grid gap-4 sm:grid-cols-2', '');
    const items: readonly { title: string; body: string; href: string }[] = [
      {
        title: 'Staff registrations',
        body: 'Owner approval queue for prospective Staff accounts (FR-1.3).',
        href: '/staff',
      },
      {
        title: 'Profiles',
        body: 'Owner manages all profiles; Staff manage their own (FR-2.1, FR-2.2).',
        href: '/staff',
      },
      {
        title: 'Fan-art moderation',
        body: 'Approve, feature, or reject pending fan-art submissions (FR-2.1).',
        href: '/gallery',
      },
      {
        title: 'Site settings',
        body: 'Live status, announcement banner, and featured TikTok links (FR-2.1).',
        href: '/',
      },
    ];
    for (const item of items) {
      const card = h('article', 'rounded border border-vb-border bg-vb-surface p-5');
      card.append(
        h('h2', 'font-bold', item.title),
        h('p', 'mt-2 text-sm text-vb-muted', item.body),
        link(item.href, 'Open', 'mt-3 inline-block text-sm font-bold text-vb-accent'),
      );
      cards.append(card);
    }
    section.append(cards);
    return section;
  },
};
