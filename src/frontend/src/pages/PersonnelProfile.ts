import { getMember } from '../services/api.ts';
import { isValidTiktokUrl } from '../services/tiktok.ts';
import { h, link } from '../components/dom.ts';
import { bannerPlate } from '../components/BannerPlate.ts';
import { avatar } from '../components/Avatar.ts';
import { setEyeClipCandidates } from '../animations/CutInTransitionOverlay.ts';
import type { PageModule } from './page.ts';

async function mountPersonnelProfile(
  root: HTMLElement,
  slug: string,
): Promise<void> {
  const title = root.querySelector<HTMLElement>('[data-profile-title]');
  const banner = root.querySelector<HTMLElement>('[data-profile-banner]');
  const portrait = root.querySelector<HTMLElement>('[data-profile-portrait]');
  const body = root.querySelector<HTMLElement>('[data-profile-body]');
  const social = root.querySelector<HTMLElement>('[data-profile-social]');
  const meta = root.querySelector<HTMLElement>('[data-profile-meta]');
  const cutIn = root.querySelector<HTMLElement>('[data-profile-cutin]');

  try {
    const member = await getMember(slug);
    const accent = member.themeAccentHex;

    if (member.cutInEyesUrl !== '') {
      setEyeClipCandidates([member.cutInEyesUrl]);
    }

    if (title !== null) {
      title.textContent = member.displayName;
    }
    if (banner !== null && accent !== '') {
      banner.setAttribute('accent', '');
      banner.style.setProperty('--vb-accent-dynamic', accent);
    }
    if (portrait !== null) {
      portrait.replaceChildren(
        avatar({
          src: member.avatarUrl,
          alt: `Full portrait of ${member.displayName}`,
          className: 'w-48 h-48 sm:w-64 sm:h-64',
          accentHex: accent,
        }),
      );
    }
    if (body !== null) {
      body.textContent = member.bio !== '' ? member.bio : 'No bio yet.';
    }
    if (meta !== null) {
      meta.textContent = `${member.organizationRole} \u2022 ${member.specialty}`;
    }
    if (social !== null) {
      social.replaceChildren();
      if (isValidTiktokUrl(member.tiktokUrl)) {
        const anchor = link(member.tiktokUrl, 'TikTok', 'text-vb-accent underline');
        anchor.target = '_blank';
        anchor.rel = 'noopener noreferrer';
        social.append(anchor);
      } else {
        social.textContent = 'No social links yet.';
      }
    }
    if (cutIn !== null && member.cutInEyesUrl !== '') {
      cutIn.replaceChildren();
      const video = document.createElement('video');
      video.muted = true;
      video.playsInline = true;
      video.src = member.cutInEyesUrl;
      video.setAttribute('aria-label', `${member.displayName} cut-in eyes`);
      video.className = 'w-full max-w-xs rounded border border-vb-border bg-black';
      cutIn.append(video);
      void video.play().catch(() => {
        // Autoplay blocked or video unavailable: keep the placeholder frame.
      });
    }
  } catch {
    if (body !== null) {
      body.textContent = 'Profile unavailable (API offline or not found).';
    }
    if (cutIn !== null) {
      cutIn.textContent = 'Cut-in art unavailable.';
    }
  }
}

export const personnelProfilePage: PageModule = {
  render(params) {
    const slug = params.slug ?? '';
    const section = h('section', 'mx-auto max-w-5xl px-4 py-12');
    const banner = bannerPlate({ text: slug, headingLevel: 1 });
    banner.setAttribute('data-profile-banner', '');
    banner.querySelector<HTMLElement>('.vb-banner-plate__title')?.setAttribute('data-profile-title', '');
    const meta = h('p', 'mt-2 text-sm text-vb-muted', 'Loading profile…');
    meta.setAttribute('data-profile-meta', '');
    const body = h('p', 'mt-6 whitespace-pre-line text-vb-ink', 'Loading…');
    body.setAttribute('data-profile-body', '');

    const portraitWrap = h('div', 'mt-6 flex items-center gap-6', '');
    const portrait = h('div', 'w-48 h-48 shrink-0', 'Loading…');
    portrait.setAttribute('data-profile-portrait', '');
    portraitWrap.append(portrait);

    const cutIn = h('div', 'mt-6 flex items-start gap-4', '');
    const cutinLabel = h('p', 'text-xs font-semibold uppercase tracking-wide text-vb-muted', 'Cut-in eyes');
    cutinLabel.classList.add('shrink-0');
    const cutinWrap = h('div', 'shrink-0', '');
    cutinWrap.setAttribute('data-profile-cutin', '');
    cutIn.append(cutinLabel, cutinWrap);

    const artRow = h('div', 'mt-6 flex gap-6', '');
    artRow.append(portraitWrap, cutIn);

    const social = h('div', 'mt-6', '');
    social.setAttribute('data-profile-social', '');

    section.append(
      banner,
      meta,
      artRow,
      body,
      social,
      link('/personnel', 'Back to Personnel directory', 'mt-10 inline-block text-vb-accent'),
    );
    return section;
  },
  mount(root, params) {
    return mountPersonnelProfile(root, params.slug ?? '');
  },
};
