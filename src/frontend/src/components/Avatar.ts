import { h } from './dom.ts';

/**
 * Member avatar: real image when `src` is present, otherwise a styled CSS
 * placeholder. Always renders meaningful alt text.
 *
 * `accentHex` tints the placeholder border when provided (themeAccentHex).
 */
export interface AvatarOptions {
  src: string;
  alt: string;
  className?: string;
  accentHex?: string;
}

export function avatar(options: AvatarOptions): HTMLElement {
  const wrap = h('div', `relative overflow-hidden rounded-full border-2 ${options.className ?? ''}`, '');
  if (options.accentHex !== undefined && options.accentHex !== '') {
    wrap.style.setProperty('--vb-avatar-accent', options.accentHex);
    wrap.classList.add('vb-avatar-accented');
  }

  if (options.src === '') {
    wrap.className = `vb-avatar-placeholder ${options.className ?? ''}`.trim();
    const label = h('span', '', options.alt);
    wrap.append(label);
    return wrap;
  }

  const img = h('img', 'block w-full h-full object-cover', '');
  img.src = options.src;
  img.alt = options.alt;
  img.decoding = 'async';
  img.loading = 'lazy';
  img.addEventListener('error', () => {
    wrap.replaceChildren();
    wrap.className = `vb-avatar-placeholder ${options.className ?? ''}`.trim();
    const label = h('span', '', `${options.alt} (image unavailable)`);
    wrap.append(label);
  });
  wrap.append(img);
  return wrap;
}
