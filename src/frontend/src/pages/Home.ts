import { getRoster, getSettings } from '../services/api.ts';
import { validTiktokUrls } from '../services/tiktok.ts';
import { fetchTiktokOembed } from '../services/oembed.ts';
import { h, link } from '../components/dom.ts';
import { bannerPlate } from '../components/BannerPlate.ts';
import { avatar } from '../components/Avatar.ts';
import type { PageModule } from './page.ts';

function livePillClass(status: string): string {
  switch (status) {
    case 'LIVE':
      return 'border-vb-crimson text-vb-crimson-bright';
    case 'COOP_OPEN':
      return 'border-vb-gold text-vb-gold';
    default:
      return 'border-vb-border text-vb-muted';
  }
}

async function renderTiktokEmbed(url: string, container: HTMLElement): Promise<void> {
  const html = await fetchTiktokOembed(url);
  if (html !== null) {
    container.innerHTML = html;
    return;
  }
  const anchor = link(url, 'Watch on TikTok', 'text-vb-accent underline');
  anchor.target = '_blank';
  anchor.rel = 'noopener noreferrer';
  container.append(anchor);
}

async function mountHome(root: HTMLElement): Promise<void> {
  const livePill = root.querySelector<HTMLElement>('[data-live-pill]');
  const liveDot = root.querySelector<HTMLElement>('[data-live-dot]');
  const ownerPortrait = root.querySelector<HTMLElement>('[data-owner-portrait]');
  const ownerName = root.querySelector<HTMLElement>('[data-owner-name]');
  const ownerLink = root.querySelector<HTMLAnchorElement>('[data-owner-link]');
  const teaserGrid = root.querySelector<HTMLElement>('[data-roster-teaser]');
  const featured = root.querySelector<HTMLElement>('[data-featured-tiktok]');

  try {
    const settings = await getSettings();
    if (livePill !== null && liveDot !== null) {
      livePill.className = `inline-flex items-center gap-2 rounded-full border px-3 py-1 text-xs font-semibold ${livePillClass(settings.liveStatus)}`;
      liveDot.className = `w-2 h-2 rounded-full ${livePillClass(settings.liveStatus).replace('border-', 'bg-')}`;
      livePill.textContent = `Live status: ${settings.liveStatus}`;
    }
    const banner = root.querySelector<HTMLElement>('[data-announcement]');
    if (banner !== null && settings.announcementBanner !== undefined) {
      if (settings.announcementBanner === '') {
        banner.replaceChildren();
      } else {
        banner.textContent = settings.announcementBanner;
      }
    }
    if (featured !== null) {
      featured.replaceChildren();
      const urls = validTiktokUrls(settings.featuredTiktokUrls);
      if (urls.length === 0) {
        featured.append(h('li', 'text-vb-muted', 'No featured videos yet.'));
      }
      for (const url of urls) {
        const item = h('li', 'mt-2', '');
        const embed = h('div', 'max-w-md rounded border border-vb-border bg-vb-surface p-2', '');
        item.append(embed);
        featured.append(item);
        void renderTiktokEmbed(url, embed);
      }
    }
  } catch {
    if (livePill !== null) {
      livePill.textContent = 'Live status: unavailable (API offline)';
    }
    if (featured !== null) {
      featured.replaceChildren();
      featured.append(h('li', 'text-vb-muted', 'Featured videos unavailable (API offline).'));
    }
  }

  try {
    const roster = await getRoster();
    const owner = roster.find((member) => member.organizationRole === 'OWNER');
    if (owner !== undefined) {
      if (ownerPortrait !== null) {
        ownerPortrait.replaceChildren(
          avatar({
            src: owner.avatarUrl,
            alt: `Portrait of ${owner.displayName}, the Owner`,
            className: 'w-40 h-40 sm:w-56 sm:h-56',
            accentHex: owner.themeAccentHex,
          }),
        );
      }
      if (ownerName !== null) {
        ownerName.textContent = owner.displayName;
      }
      if (ownerLink !== null) {
        ownerLink.href = `/personnel/${encodeURIComponent(owner.slug)}`;
      }
    }
    if (teaserGrid !== null) {
      teaserGrid.replaceChildren();
      const teaser = roster.slice(0, 3);
      for (const member of teaser) {
        const card = h(
          'article',
          'rounded border border-vb-border bg-vb-surface p-4 flex items-center gap-3',
        );
        if (member.themeAccentHex !== undefined && member.themeAccentHex !== '') {
          card.style.setProperty('--vb-card-accent', member.themeAccentHex);
          card.classList.add('vb-card-accented');
        }
        card.append(
          avatar({
            src: member.avatarUrl,
            alt: `Portrait of ${member.displayName}`,
            className: 'w-14 h-14 shrink-0',
            accentHex: member.themeAccentHex,
          }),
        );
        const nameWrapper = h('div', 'flex-1 min-w-0', '');
        nameWrapper.append(
          link(
            `/personnel/${encodeURIComponent(member.slug)}`,
            member.displayName,
            'block font-bold text-vb-ink hover:text-vb-accent',
          ),
        );
        card.append(nameWrapper);
        card.append(
          h(
            'p',
            'text-xs text-vb-muted',
            `${member.organizationRole} \u2022 ${member.specialty}`,
          ),
        );
        teaserGrid.append(card);
      }
      if (teaser.length === 0) {
        teaserGrid.append(h('p', 'text-vb-muted', 'No roster members yet.'));
      }
    }
  } catch {
    if (ownerPortrait !== null) {
      ownerPortrait.replaceChildren(h('p', 'text-vb-muted', 'Portrait unavailable.'));
    }
    if (teaserGrid !== null) {
      teaserGrid.replaceChildren(
        h('p', 'text-vb-muted', 'Personnel directory unavailable (API offline).'),
      );
    }
  }
}

export const homePage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-16');
    section.append(bannerPlate({ text: 'Welcome', headingLevel: 1 }));
    section.append(
      h('h1', 'mt-3 text-5xl font-black tracking-tight', 'ViazBastion'),
    );
    section.append(
      h(
        'p',
        'mt-4 max-w-2xl text-vb-muted',
        'Home of the Owner, the Personnel team, and community fan works. Browse the personnel directory, gallery, and open commissions.',
      ),
    );

    const announcement = h('p', 'mt-6 hidden rounded border border-vb-border px-4 py-3', '');
    announcement.setAttribute('data-announcement', '');
    section.append(announcement);

    const hero = h('div', 'mt-8 flex flex-col sm:flex-row sm:items-start gap-6');
    const ownerPortrait = h('div', 'w-40 h-40 sm:w-56 sm:h-56 shrink-0', 'Loading…');
    ownerPortrait.setAttribute('data-owner-portrait', '');
    const ownerInfo = h('div', 'flex flex-col gap-2');
    const liveRow = h('div', 'flex items-center gap-3');
    const liveDot = h('span', 'w-2 h-2 rounded-full', '');
    liveDot.setAttribute('data-live-dot', '');
    const livePill = h('span', 'inline-flex items-center gap-2 rounded-full border px-3 py-1 text-xs font-semibold', 'Live status: loading…');
    livePill.setAttribute('data-live-pill', '');
    liveRow.append(liveDot, livePill);
    const ownerName = h('h2', 'text-xl font-black text-vb-ink', 'Loading Owner…');
    ownerName.setAttribute('data-owner-name', '');
    const ownerLink = link('#', 'View Owner profile', 'inline-block text-sm font-bold text-vb-accent');
    ownerLink.setAttribute('data-owner-link', '');
    ownerInfo.append(liveRow, ownerName, ownerLink);
    hero.append(ownerPortrait, ownerInfo);
    section.append(hero);

    section.append(
      bannerPlate({ text: 'Roster teaser', headingLevel: 2 }),
    );
    const teaserGrid = h(
      'div',
      'mt-4 grid gap-3 sm:grid-cols-3',
      'Loading roster teaser…',
    );
    teaserGrid.setAttribute('data-roster-teaser', '');
    section.append(teaserGrid);

    section.append(
      h('h2', 'mt-12 text-xl font-bold text-vb-ink', 'Featured videos'),
    );
    const featured = h('ul', 'mt-3 list-disc space-y-2 pl-5', '');
    featured.setAttribute('data-featured-tiktok', '');
    section.append(featured);
    return section;
  },
  mount: mountHome,
};
