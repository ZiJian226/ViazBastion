import { PRIMARY_LINKS } from './TopBar.ts';
import { h, link } from './dom.ts';

/**
 * FR-3.2: BottomBar lists all public Primary and Secondary pages.
 * Strictly excludes `/login`, `/register`, and role-restricted
 * dashboard / profile-edit routes (none are listed below).
 */
const SECONDARY_LINKS: readonly { href: string; label: string }[] = [
  { href: '/about', label: 'About' },
  { href: '/terms', label: 'Terms' },
];

export function renderBottomBar(): HTMLElement {
  const footer = h('footer', 'border-t border-vb-border bg-vb-surface');
  const inner = h('div', 'mx-auto max-w-6xl px-4 py-8');

  const nav = h('nav', 'flex flex-wrap gap-x-6 gap-y-3', '');
  nav.setAttribute('aria-label', 'Footer');
  for (const item of [...PRIMARY_LINKS, ...SECONDARY_LINKS]) {
    nav.append(
      link(
        item.href,
        item.label,
        'text-sm font-semibold text-vb-muted hover:text-vb-accent',
      ),
    );
  }
  inner.append(nav);

  const year = String(new Date().getFullYear());
  inner.append(
    h(
      'p',
      'mt-6 text-xs text-vb-muted',
      `ViazBastion ${year}. Unofficial fan hub. Content is loaded from the API at runtime.`,
    ),
  );
  inner.append(h('p', 'mt-2 text-xs text-vb-muted', 'API status: checking...'));
  footer.append(inner);
  return footer;
}
