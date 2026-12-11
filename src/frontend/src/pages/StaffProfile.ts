import { getMember } from '../services/api.ts';
import { isValidTiktokUrl } from '../services/tiktok.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

async function mountStaffProfile(
  root: HTMLElement,
  slug: string,
): Promise<void> {
  const body = root.querySelector<HTMLElement>('[data-profile-body]');
  const social = root.querySelector<HTMLElement>('[data-profile-social]');
  try {
    const member = await getMember(slug);
    const title = root.querySelector<HTMLElement>('[data-profile-title]');
    if (title !== null) {
      title.textContent = member.displayName;
    }
    if (body !== null) {
      body.textContent = member.bio !== '' ? member.bio : 'No bio yet.';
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
    const meta = root.querySelector<HTMLElement>('[data-profile-meta]');
    if (meta !== null) {
      meta.textContent = `${member.organizationRole} - ${member.specialty}`;
    }
  } catch {
    if (body !== null) {
      body.textContent = 'Profile unavailable (API offline or not found).';
    }
  }
}

export const staffProfilePage: PageModule = {
  render(params) {
    const slug = params.slug ?? '';
    const section = h('section', 'mx-auto max-w-4xl px-4 py-12');
    const title = h('h1', 'text-4xl font-black', slug);
    title.setAttribute('data-profile-title', '');
    const meta = h('p', 'mt-2 text-sm text-vb-muted', 'Loading profile...');
    meta.setAttribute('data-profile-meta', '');
    const body = h('p', 'mt-6 whitespace-pre-line text-vb-ink', 'Loading...');
    body.setAttribute('data-profile-body', '');
    const social = h('div', 'mt-6', '');
    social.setAttribute('data-profile-social', '');
    section.append(
      title,
      meta,
      body,
      social,
      link('/staff', 'Back to Staff directory', 'mt-10 inline-block text-vb-accent'),
    );
    return section;
  },
  mount(root, params) {
    return mountStaffProfile(root, params.slug ?? '');
  },
};
