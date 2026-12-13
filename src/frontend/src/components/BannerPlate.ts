import { h } from './dom.ts';

/**
 * Reusable ornamental section-header "banner-plate".
 *
 * CSS/SVG stand-in for the real banner-plate PNGs (not yet uploaded to Object
 * Storage). Swap the ornamental mark / background for image assets later
 * without changing the call sites.
 *
 * Accepts an optional per-member accent override (`themeAccentHex`) which
 * recolors the ornamental accent via the `--vb-accent-dynamic` CSS variable.
 */
export interface BannerPlateOptions {
  text: string;
  accentHex?: string;
  headingLevel?: 1 | 2 | 3;
}

export function bannerPlate(options: BannerPlateOptions): HTMLElement {
  const level = options.headingLevel ?? 2;
  const Tag = level === 1 ? 'h1' : level === 3 ? 'h3' : 'h2';

  const root = h('div', 'vb-banner-plate', '');
  root.setAttribute('role', 'heading');
  root.setAttribute('aria-level', String(level));

  if (options.accentHex !== undefined && options.accentHex !== '') {
    root.setAttribute('accent', '');
    root.style.setProperty('--vb-accent-dynamic', options.accentHex);
  }

  const mark = h('span', 'vb-banner-plate__mark', '');
  const rule = h('div', 'vb-banner-plate__rule', '');
  const title = h(Tag, 'vb-banner-plate__title', options.text);

  root.append(mark, rule, title);
  return root;
}
