import { getRoster, getSettings } from '../services/api.ts';
import { validTiktokUrls } from '../services/tiktok.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountHome(root: HTMLElement): Promise<void> {
  const liveStatus = root.querySelector<HTMLElement>('[data-live-status]');
  const featured = root.querySelector<HTMLElement>('[data-featured-tiktok]');
  const ownerCard = root.querySelector<HTMLElement>('[data-owner-card]');

  try {
    const settings = await getSettings();
    if (liveStatus !== null) {
      liveStatus.textContent = `Live status: ${settings.liveStatus}`;
    }
    if (settings.announcementBanner !== '') {
      const banner = root.querySelector<HTMLElement>('[data-announcement]');
      if (banner !== null) {
        banner.textContent = settings.announcementBanner;
      }
    }
    if (featured !== null) {
      featured.replaceChildren();
      for (const url of validTiktokUrls(settings.featuredTiktokUrls)) {
        const anchor = link(url, 'Featured TikTok', 'text-vb-accent underline');
        anchor.target = '_blank';
        anchor.rel = 'noopener noreferrer';
        const item = h('li', '');
        item.append(anchor);
        featured.append(item);
      }
      if (featured.childElementCount === 0) {
        featured.append(h('li', 'text-vb-muted', 'No featured videos yet.'));
      }
    }
  } catch {
    if (liveStatus !== null) {
      liveStatus.textContent = 'Live status: unavailable (API offline)';
    }
  }

  try {
    const roster = await getRoster();
    const owner = roster.find((member) => member.organizationRole === 'OWNER');
    if (owner !== undefined && ownerCard !== null) {
      ownerCard.replaceChildren(
        link(
          `/staff/${encodeURIComponent(owner.slug)}`,
          `Meet the Owner: ${owner.displayName}`,
          'font-bold text-vb-accent',
        ),
      );
    }
  } catch {
    if (ownerCard !== null) {
      ownerCard.textContent = 'Staff directory unavailable (API offline).';
    }
  }
}

export const homePage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-16');
    section.append(
      h('p', 'text-sm font-bold uppercase tracking-widest text-vb-accent', 'Welcome'),
      h('h1', 'mt-3 text-5xl font-black', 'ViazBastion'),
      h(
        'p',
        'mt-4 max-w-2xl text-vb-muted',
        'Home of the Owner, the Staff team, and community fan works. Browse the staff directory, gallery, and open commissions.',
      ),
    );
    const announcement = h(
      'p',
      'mt-6 hidden rounded border border-vb-border px-4 py-3',
      '',
    );
    announcement.setAttribute('data-announcement', '');
    section.append(announcement);

    const liveStatus = h('p', 'mt-4 text-sm text-vb-muted', 'Live status: loading...');
    liveStatus.setAttribute('data-live-status', '');
    section.append(liveStatus);

    section.append(
      h('h2', 'mt-10 text-xl font-bold', 'Featured videos'),
    );
    const featured = h('ul', 'mt-3 list-disc space-y-2 pl-5', '');
    featured.setAttribute('data-featured-tiktok', '');
    const ownerCard = h('p', 'mt-8', 'Loading Owner profile...');
    ownerCard.setAttribute('data-owner-card', '');
    section.append(featured, ownerCard);
    return section;
  },
  mount: mountHome,
};
