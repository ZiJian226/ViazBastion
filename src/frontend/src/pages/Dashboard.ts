import { checkSession, getRoster } from '../services/api.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

interface DashboardItem {
  title: string;
  body: string;
  href: string;
}

async function mountDashboard(root: HTMLElement): Promise<void> {
  const body = root.querySelector<HTMLElement>('[data-dashboard-body]');
  if (body === null) {
    return;
  }
  try {
    const authed = await checkSession();
    if (!authed) {
      body.replaceChildren(
        h('p', 'text-vb-muted', 'Please log in to view the dashboard.'),
        link('/login', 'Go to login', 'mt-4 inline-block text-vb-accent'),
      );
      return;
    }
    const roster = await getRoster();
    const isOwner = roster.some((member) => member.organizationRole === 'OWNER');
    body.replaceChildren();
    if (isOwner) {
      const items: readonly DashboardItem[] = [
        {
        title: 'Personnel registrations',
        body: 'Owner approval queue for prospective Personnel accounts (FR-1.3).',
          href: '/personnel',
        },
        {
          title: 'Profiles',
          body: 'Owner manages the Owner and Personnel profiles (FR-2.1).',
          href: '/personnel',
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
      const cards = h('div', 'mt-8 grid gap-4 sm:grid-cols-2', '');
      for (const item of items) {
        const card = h('article', 'rounded border border-vb-border bg-vb-surface p-5');
        card.append(h('h2', 'font-bold', item.title));
        card.append(h('p', 'mt-2 text-sm text-vb-muted', item.body));
        card.append(link(item.href, 'Open', 'mt-3 inline-block text-sm font-bold text-vb-accent'));
        cards.append(card);
      }
      body.append(cards);
    } else {
      const items: readonly DashboardItem[] = [
        {
          title: 'My profile',
          body: 'Personnel manage their own profile details (FR-2.2).',
          href: '/personnel',
        },
        {
          title: 'My commissions',
          body: 'Personnel manage commission availability and showcase links (FR-2.2).',
          href: '/commissions',
        },
      ];
      const cards = h('div', 'mt-8 grid gap-4 sm:grid-cols-2', '');
      for (const item of items) {
        const card = h('article', 'rounded border border-vb-border bg-vb-surface p-5');
        card.append(h('h2', 'font-bold', item.title));
        card.append(h('p', 'mt-2 text-sm text-vb-muted', item.body));
        card.append(link(item.href, 'Open', 'mt-3 inline-block text-sm font-bold text-vb-accent'));
        cards.append(card);
      }
      body.append(cards);
    }
  } catch {
    body.replaceChildren(
      h('p', 'text-vb-muted', 'Dashboard unavailable (API offline).'),
    );
  }
}

export const dashboardPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Dashboard'),
      h(
        'p',
        'mt-3 text-vb-muted',
        'Role-gated management area: the Owner master dashboard or the Personnel self-management view.',
      ),
    );
    const body = h('div', 'mt-8', 'Loading dashboard...');
    body.setAttribute('data-dashboard-body', '');
    section.append(body);
    return section;
  },
  mount: mountDashboard,
};
