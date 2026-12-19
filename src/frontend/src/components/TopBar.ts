import { h, link } from './dom.ts';

/** FR-3.1: TopBar shows links exclusively to Primary Pages. */
export const PRIMARY_LINKS: readonly { href: string; label: string }[] = [
  { href: '/', label: 'Home' },
  { href: '/personnel', label: 'Personnel' },
  { href: '/gallery', label: 'Gallery' },
  { href: '/commissions', label: 'Commissions' },
];

/** Person icon target: `/login` for PublicViewer, `/dashboard` when authenticated. */
export function accountHref(isAuthenticated: boolean): string {
  return isAuthenticated ? '/dashboard' : '/login';
}

function personIcon(): SVGSVGElement {
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('width', '22');
  svg.setAttribute('height', '22');
  svg.setAttribute('aria-hidden', 'true');
  svg.setAttribute('fill', 'currentColor');
  const path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
  path.setAttribute(
    'd',
    'M12 3a4.5 4.5 0 1 1 0 9 4.5 4.5 0 0 1 0-9zm0 11c4.7 0 8 2.4 8 5.5V21H4v-1.5C4 16.4 7.3 14 12 14z',
  );
  svg.append(path);
  return svg;
}

export interface TopBarOptions {
  currentPath: string;
  isAuthenticated: boolean;
}

export function renderTopBar(options: TopBarOptions): HTMLElement {
  const header = h(
    'header',
    'sticky top-0 z-40 border-b border-vb-border bg-vb-bg/90 backdrop-blur',
  );
  const bar = h(
    'div',
    'mx-auto flex max-w-6xl items-center gap-6 px-4 py-3',
  );

  const brand = link('/', 'ViazBastion', 'text-lg font-black tracking-wide text-vb-ink');
  bar.append(brand);

  const nav = h('nav', 'ml-auto flex items-center gap-5', '');
  nav.setAttribute('aria-label', 'Primary');
  for (const item of PRIMARY_LINKS) {
    const isActive =
      item.href === '/'
        ? options.currentPath === '/'
        : options.currentPath === item.href ||
          options.currentPath.startsWith(`${item.href}/`);
    const anchor = link(
      item.href,
      item.label,
      isActive
        ? 'text-sm font-bold text-vb-accent'
        : 'text-sm font-semibold text-vb-ink hover:text-vb-accent',
    );
    if (isActive) {
      anchor.setAttribute('aria-current', 'page');
    }
    nav.append(anchor);
  }

  const account = link(
    accountHref(options.isAuthenticated),
    '',
    'ml-1 inline-flex h-10 w-10 items-center justify-center rounded-full border border-vb-border text-vb-ink hover:border-vb-accent hover:text-vb-accent',
  );
  account.setAttribute(
    'aria-label',
    options.isAuthenticated ? 'Go to dashboard' : 'Go to login',
  );
  account.append(personIcon());
  nav.append(account);

  bar.append(nav);
  header.append(bar);
  return header;
}
