import { getRoster } from '../services/api.ts';
import { h, link } from '../components/dom.ts';
import { bannerPlate } from '../components/BannerPlate.ts';
import { avatar } from '../components/Avatar.ts';
import type { PageModule } from './page.ts';

function specialtyLabel(specialty: string): string {
  return specialty.replace(/_/g, ' ');
}

function mountPersonnel(root: HTMLElement): Promise<void> {
  const grid = root.querySelector<HTMLElement>('[data-roster-grid]');
  if (grid === null) {
    return Promise.resolve();
  }
  return (async () => {
    try {
      const roster = await getRoster();
      grid.replaceChildren();
      const sorted = [...roster].sort((a, b) => a.displayName.localeCompare(b.displayName));
      for (const member of sorted) {
        const isOwner = member.organizationRole === 'OWNER';
        const card = h(
          'article',
          isOwner
            ? 'rounded border-2 border-vb-accent bg-vb-surface p-5 cursor-pointer'
            : 'rounded border border-vb-border bg-vb-surface p-5 cursor-pointer',
        );
        if (member.themeAccentHex !== undefined && member.themeAccentHex !== '') {
          card.style.setProperty('--vb-card-accent', member.themeAccentHex);
          card.classList.add('vb-card-accented');
        }
        if (isOwner) {
          card.setAttribute('aria-label', `${member.displayName} (Owner)`);
        }

        const nameLink = link(
          `/personnel/${encodeURIComponent(member.slug)}`,
          member.displayName,
          'block font-bold text-vb-ink hover:text-vb-accent',
        );
        nameLink.setAttribute('aria-label', `View profile for ${member.displayName}`);

        const badge = h(
          'span',
          'inline-flex items-center gap-1 rounded border px-2 py-0.5 text-xs font-semibold uppercase tracking-wide',
          specialtyLabel(member.specialty),
        );
        badge.classList.add(isOwner ? 'border-vb-accent text-vb-accent' : 'border-vb-border text-vb-muted');

        const role = h(
          'p',
          'mt-1 text-xs text-vb-muted',
          member.organizationRole,
        );

        const content = h('div', 'flex flex-col gap-2', '');
        const avatarAndName = h('div', 'flex items-center gap-3', '');
        avatarAndName.append(
          avatar({
            src: member.avatarUrl,
            alt: `Portrait of ${member.displayName}`,
            className: 'w-16 h-16 shrink-0',
            accentHex: member.themeAccentHex,
          }),
        );
        const nameWrapper = h('div', 'flex-1 min-w-0', '');
        nameWrapper.append(nameLink);
        avatarAndName.append(nameWrapper);
        content.append(avatarAndName, badge, role);
        card.append(content);

        // Make the whole card surface activatable while keeping the name link
        // as the single keyboard-focusable target.
        card.addEventListener('click', () => {
          nameLink.focus();
          nameLink.click();
        });
        card.addEventListener('keydown', (event) => {
          if (event.key === 'Enter' || event.key === ' ') {
            event.preventDefault();
            nameLink.click();
          }
        });

        grid.append(card);
      }
      if (grid.childElementCount === 0) {
        grid.append(h('p', 'text-vb-muted', 'No personnel profiles yet.'));
      }
    } catch {
      grid.replaceChildren(
        h('p', 'text-vb-muted', 'Personnel directory unavailable (API offline).'),
      );
    }
  })();
}

export const personnelPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-6xl px-4 py-12');
    section.append(bannerPlate({ text: 'Personnel', headingLevel: 1 }));
    section.append(
      h(
        'p',
        'mt-3 text-vb-muted',
        'The Owner and Personnel team. The Owner profile is highlighted.',
      ),
    );
    const grid = h(
      'div',
      'mt-8 grid gap-4 sm:grid-cols-2 lg:grid-cols-3',
      'Loading personnel directory…',
    );
    grid.setAttribute('data-roster-grid', '');
    section.append(grid);
    return section;
  },
  mount: mountPersonnel,
};
