import { h, isReducedMotion } from './dom.ts';

export type MediaKind = 'image' | 'video';

export interface MediaCarouselItem {
  kind: MediaKind;
  src: string;
  poster?: string;
  caption?: string;
}

export interface MediaCarouselOptions {
  items: readonly MediaCarouselItem[];
  className?: string;
  label?: string;
  aspectRatio?: string;
}

export interface MediaCarouselHandle {
  updateItems(items: readonly MediaCarouselItem[]): void;
  destroy(): void;
}

type EmbedPlatform = 'youtube' | 'twitch' | 'tiktok';

const YOUTUBE_ID_PATTERN = /^[A-Za-z0-9_-]{11}$/;
const YOUTUBE_PATH_MARKERS = ['/embed/', '/shorts/', '/live/'];
const TIKTOK_VIDEO_ID_PATTERN = /^\d+$/;

function embedPlatform(src: string): EmbedPlatform | null {
  let hostname: string;
  try {
    hostname = new URL(src).hostname.toLowerCase();
  } catch {
    return null;
  }

  if (
    hostname === 'youtube.com' ||
    hostname === 'www.youtube.com' ||
    hostname === 'm.youtube.com' ||
    hostname === 'youtube-nocookie.com' ||
    hostname === 'www.youtube-nocookie.com' ||
    hostname === 'youtu.be'
  ) {
    return 'youtube';
  }
  if (hostname === 'twitch.tv' || hostname === 'www.twitch.tv') {
    return 'twitch';
  }
  if (
    hostname === 'tiktok.com' ||
    hostname === 'www.tiktok.com' ||
    hostname === 'vm.tiktok.com' ||
    hostname === 'vt.tiktok.com'
  ) {
    return 'tiktok';
  }
  return null;
}

function youtubeVideoId(src: string): string | null {
  let url: URL;
  try {
    url = new URL(src);
  } catch {
    return null;
  }

  const queryId = url.searchParams.get('v');
  if (queryId !== null && YOUTUBE_ID_PATTERN.test(queryId)) {
    return queryId;
  }

  if (url.hostname.toLowerCase() === 'youtu.be') {
    const candidate = url.pathname.replace(/^\/+/, '');
    return YOUTUBE_ID_PATTERN.test(candidate) ? candidate : null;
  }

  for (const marker of YOUTUBE_PATH_MARKERS) {
    const start = url.pathname.indexOf(marker);
    if (start === -1) {
      continue;
    }
    const candidate = url.pathname.slice(start + marker.length).split('/')[0] ?? '';
    if (YOUTUBE_ID_PATTERN.test(candidate)) {
      return candidate;
    }
  }

  return null;
}

function twitchParent(): string {
  const hostname = typeof window === 'undefined' ? '' : window.location.hostname;
  return encodeURIComponent(hostname.length > 0 ? hostname : 'localhost');
}

function twitchEmbedSrc(src: string, autoplay: boolean): string | null {
  let url: URL;
  try {
    url = new URL(src);
  } catch {
    return null;
  }

  const hostname = url.hostname.toLowerCase();
  if (hostname !== 'twitch.tv' && hostname !== 'www.twitch.tv') {
    return null;
  }

  const parent = twitchParent();
  const path = url.pathname.replace(/^\/+/, '').replace(/\/+$/, '');
  const autoplayValue = autoplay ? 'true' : 'false';
  const controlsValue = autoplay ? 'false' : 'true';

  const video = /^videos\/(\d+)$/.exec(path);
  if (video !== null) {
    return `https://player.twitch.tv/?video=${video[1]}&autoplay=${autoplayValue}&muted=true&controls=${controlsValue}&parent=${parent}`;
  }

  const clip =
    /^clips\/([A-Za-z0-9_-]+)$/.exec(path) ?? /^clip\/([A-Za-z0-9_-]+)$/.exec(path);
  if (clip !== null) {
    return `https://player.twitch.tv/?clip=${clip[1]}&autoplay=${autoplayValue}&muted=true&controls=${controlsValue}&parent=${parent}`;
  }

  const channel =
    /^channel\/([A-Za-z0-9_]+)$/.exec(path) ?? /^([A-Za-z0-9_]+)$/.exec(path);
  if (channel !== null) {
    return `https://www.twitch.tv/embed/${channel[1]}?autoplay=${autoplayValue}&muted=true&controls=${controlsValue}&parent=${parent}`;
  }

  return null;
}

function tiktokVideoId(src: string): string | null {
  let url: URL;
  try {
    url = new URL(src);
  } catch {
    return null;
  }

  const hostname = url.hostname.toLowerCase();
  const isTiktok =
    hostname === 'tiktok.com' ||
    hostname === 'www.tiktok.com' ||
    hostname === 'vm.tiktok.com' ||
    hostname === 'vt.tiktok.com';
  if (!isTiktok) {
    return null;
  }

  const match = /\/video\/(\d+)/.exec(url.pathname);
  const id = match?.[1] ?? null;
  return id !== null && TIKTOK_VIDEO_ID_PATTERN.test(id) ? id : null;
}

function youtubeEmbedSrc(id: string, autoplay: boolean): string {
  const params = new URLSearchParams({
    autoplay: autoplay ? '1' : '0',
    mute: '1',
    playsinline: '1',
    rel: '0',
    controls: autoplay ? '0' : '1',
  });
  return `https://www.youtube.com/embed/${id}?${params.toString()}`;
}

function tiktokEmbedSrc(id: string, autoplay: boolean): string {
  const params = new URLSearchParams({
    autoplay: autoplay ? '1' : '0',
    mute: '1',
    controls: autoplay ? '0' : '1',
    progress: '0',
    loop: '0',
  });
  return `https://www.tiktok.com/player/v1/${id}?${params.toString()}`;
}

function buildEmbedSrc(src: string, autoplay: boolean): string | null {
  const platform = embedPlatform(src);
  if (platform === null) {
    return null;
  }

  switch (platform) {
    case 'youtube': {
      const id = youtubeVideoId(src);
      return id === null ? null : youtubeEmbedSrc(id, autoplay);
    }
    case 'twitch':
      return twitchEmbedSrc(src, autoplay);
    case 'tiktok': {
      const id = tiktokVideoId(src);
      return id === null ? null : tiktokEmbedSrc(id, autoplay);
    }
  }
}

function slideLabel(
  item: MediaCarouselItem,
  index: number,
  total: number,
): string {
  const caption = item.caption?.trim();
  const ordinal = String(index + 1);
  const totalLabel = String(total);
  const label =
    caption ||
    `${item.kind === 'image' ? 'Image' : 'Video'} ${ordinal}`;
  return total > 1 ? `${label} (${ordinal} of ${totalLabel})` : label;
}

export function mediaCarousel(options: MediaCarouselOptions): HTMLElement & MediaCarouselHandle {
  const items: MediaCarouselItem[] = options.items
    .filter((item) => item.src !== '')
    .map((item) => ({ ...item }));

  let index = 0;
  let observer: IntersectionObserver | null = null;
  const slideItems = new WeakMap<HTMLElement, MediaCarouselItem>();

  const root = h('div', `vb-media-carousel ${options.className ?? ''}`.trim(), '');
  root.setAttribute('role', 'region');
  root.setAttribute('aria-roledescription', 'carousel');
  root.setAttribute('aria-label', options.label ?? 'Media carousel');
  root.tabIndex = 0;

  const viewport = h('div', 'vb-media-carousel__viewport', '');
  const track = h('div', 'vb-media-carousel__track', '');
  const empty = h('p', 'vb-media-carousel__empty', 'No media to display.');
  const footer = h('div', 'vb-media-carousel__footer', '');
  const counter = h('span', 'vb-media-carousel__counter', '');
  const dots = h('div', 'vb-media-carousel__dots', '');

  const previous = h('button', 'vb-media-carousel__nav vb-media-carousel__nav--previous', '\u2039');
  previous.type = 'button';
  previous.setAttribute('aria-label', 'Previous media');

  const next = h('button', 'vb-media-carousel__nav vb-media-carousel__nav--next', '\u203A');
  next.type = 'button';
  next.setAttribute('aria-label', 'Next media');

  viewport.append(track, empty, previous, next);
  footer.append(dots, counter);
  root.append(viewport, footer);

  function mountMedia(
    slide: HTMLElement,
    item: MediaCarouselItem,
    autoplay: boolean,
  ): void {
    if (slide.dataset.mounted === 'true') {
      return;
    }

    slide.dataset.mounted = 'true';

    const media = slide.firstElementChild;
    if (!(media instanceof HTMLDivElement)) {
      return;
    }

    const caption = item.caption?.trim() || 'Media';

    if (item.kind === 'image') {
      const image = h('img', 'vb-media-carousel__media-img', '');
      image.src = item.src;
      image.alt = caption;
      image.loading = 'lazy';
      image.decoding = 'async';
      image.addEventListener('error', () => {
        image.remove();
        media.append(h('p', 'vb-media-carousel__fallback', 'Image unavailable.'));
      });
      media.append(image);
      return;
    }

    const platform = embedPlatform(item.src);
    const embed = buildEmbedSrc(item.src, autoplay);

    if (platform !== null) {
      if (embed === null) {
        const card = h('div', 'vb-media-carousel__linkcard', '');
        const platformName = platform === 'youtube' ? 'YouTube' : platform === 'twitch' ? 'Twitch' : 'TikTok';
        card.append(
          h('p', 'vb-media-carousel__link-label', item.caption?.trim() || `Open ${platformName} video`),
        );
        const anchor = h('a', 'vb-media-carousel__link', `Open ${platformName}`);
        anchor.href = item.src;
        anchor.target = '_blank';
        anchor.rel = 'noopener noreferrer';
        card.append(anchor);
        media.append(card);
        return;
      }

      const frame = h('iframe', 'vb-media-carousel__embed', '');
      frame.src = embed;
      frame.title = caption;
      frame.allow = 'autoplay; encrypted-media; picture-in-picture; fullscreen';
      frame.setAttribute('allowfullscreen', '');
      frame.setAttribute('loading', 'lazy');
      media.append(frame);
      return;
    }

    const video = h('video', 'vb-media-carousel__video', '');
    video.muted = true;
    video.playsInline = true;
    video.preload = 'none';
    video.setAttribute('aria-label', caption);
    if (item.poster !== undefined && item.poster !== '') {
      video.poster = item.poster;
    }
    video.src = item.src;
    video.addEventListener('error', () => {
      video.remove();
      media.append(h('p', 'vb-media-carousel__fallback', 'Video unavailable.'));
    });
    media.append(video);

    if (autoplay) {
      video.muted = true;
      void video.play().catch(() => {
        return;
      });
    }
  }

  function startObserver(): void {
    observer?.disconnect();

    if (typeof IntersectionObserver === 'undefined') {
      for (const slide of Array.from(track.children)) {
        if (!(slide instanceof HTMLElement) || slide.dataset.mounted === 'true') {
          continue;
        }
        const item = slideItems.get(slide);
        if (item !== undefined) {
          mountMedia(slide, item, false);
        }
      }
      return;
    }

    observer = new IntersectionObserver(
      (entries) => {
        for (const entry of entries) {
          if (!entry.isIntersecting) {
            continue;
          }
          const slide = entry.target as HTMLElement;
          if (slide.dataset.mounted === 'true') {
            observer?.unobserve(slide);
            continue;
          }
          const item = slideItems.get(slide);
          if (item === undefined) {
            observer?.unobserve(slide);
            continue;
          }
          mountMedia(slide, item, false);
          observer?.unobserve(slide);
        }
      },
      { rootMargin: '200px 0px' },
    );

    for (const slide of Array.from(track.children)) {
      if (slide instanceof HTMLElement && slide.dataset.mounted !== 'true') {
        observer.observe(slide);
      }
    }
  }

  function updateControls(): void {
    const hasItems = items.length > 0;

    previous.hidden = !hasItems;
    next.hidden = !hasItems;
    footer.hidden = !hasItems;
    empty.hidden = hasItems;

    if (!hasItems) {
      track.style.transform = 'translate3d(0, 0, 0)';
      return;
    }

    if (index >= items.length) {
      index = items.length - 1;
    }
    if (index < 0) {
      index = 0;
    }

    track.style.transform =
      'translate3d(' + String(-index * 100) + '%, 0, 0)';
    counter.textContent = String(index + 1) + ' / ' + String(items.length);
    dots.hidden = items.length < 2;

    for (const [dotIndex, dot] of Array.from(dots.children).entries()) {
      if (!(dot instanceof HTMLButtonElement)) {
        continue;
      }
      dot.classList.toggle('is-active', dotIndex === index);
      dot.setAttribute('aria-current', dotIndex === index ? 'true' : 'false');
    }

    previous.disabled = index === 0;
    next.disabled = index === items.length - 1;
  }

  function goTo(nextIndex: number): void {
    if (items.length === 0) {
      return;
    }
    const clamped = Math.min(items.length - 1, Math.max(0, nextIndex));
    if (clamped === index) {
      return;
    }
    index = clamped;
    updateControls();
  }

  function renderSlides(): void {
    track.replaceChildren();
    dots.replaceChildren();

    items.forEach((item, itemIndex) => {
      const slide = h('figure', 'vb-media-carousel__slide', '');
      slide.style.aspectRatio = options.aspectRatio ?? '16 / 9';
      slide.setAttribute('role', 'group');
      slide.setAttribute('aria-roledescription', 'slide');
      slide.setAttribute('aria-label', slideLabel(item, itemIndex, items.length));

      const media = h('div', 'vb-media-carousel__media', '');
      const caption = h('figcaption', 'vb-media-carousel__caption', item.caption ?? '');
      if (item.caption === undefined || item.caption === '') {
        caption.classList.add('vb-media-carousel__caption--hidden');
      }
      slide.append(media, caption);
      slideItems.set(slide, item);

      const shouldAutoplay = item.kind === 'video' && !isReducedMotion();

      slide.addEventListener('pointerenter', () => {
        if (item.kind !== 'video') {
          return;
        }
        if (slide.dataset.mounted !== 'true') {
          mountMedia(slide, item, shouldAutoplay);
          return;
        }
        if (!shouldAutoplay) {
          return;
        }
        const video = media.querySelector('video');
        if (video instanceof HTMLVideoElement) {
          video.muted = true;
          void video.play().catch(() => {
            return;
          });
          return;
        }
        const frame = media.querySelector('iframe');
        if (frame instanceof HTMLIFrameElement) {
          const autoplaySrc = buildEmbedSrc(item.src, true);
          if (autoplaySrc !== null && frame.src !== autoplaySrc) {
            frame.src = autoplaySrc;
          }
        }
      });

      slide.addEventListener('pointerleave', () => {
        const mediaElement = slide.firstElementChild;
        if (!(mediaElement instanceof HTMLDivElement)) {
          return;
        }
        const video = mediaElement.querySelector('video');
        if (video instanceof HTMLVideoElement && !isReducedMotion()) {
          video.pause();
        }
      });

      if (item.kind === 'video' && isReducedMotion()) {
        slide.addEventListener('click', () => {
          const mediaElement = slide.firstElementChild;
          if (!(mediaElement instanceof HTMLDivElement)) {
            return;
          }
          const video = mediaElement.querySelector('video');
          if (!(video instanceof HTMLVideoElement)) {
            return;
          }
          if (video.paused) {
            video.muted = true;
            void video.play().catch(() => {
              return;
            });
          } else {
            video.pause();
          }
        });
      }

      track.append(slide);
    });

    for (let itemIndex = 0; itemIndex < items.length; itemIndex += 1) {
      const dot = h('button', 'vb-media-carousel__dot', '');
      dot.type = 'button';
      dot.setAttribute('aria-label', 'Go to slide ' + String(itemIndex + 1) + ' of ' + String(items.length));
      dot.addEventListener('click', () => {
        goTo(itemIndex);
      });
      dots.append(dot);
    }

    startObserver();
  }

  previous.addEventListener('click', () => {
    goTo(index - 1);
  });
  next.addEventListener('click', () => {
    goTo(index + 1);
  });

  root.addEventListener('keydown', (event: KeyboardEvent) => {
    if (event.key === 'ArrowLeft') {
      event.preventDefault();
      goTo(index - 1);
    } else if (event.key === 'ArrowRight') {
      event.preventDefault();
      goTo(index + 1);
    }
  });

  function updateItems(nextItems: readonly MediaCarouselItem[]): void {
    items.length = 0;
    for (const item of nextItems) {
      if (item.src !== '') {
        items.push({ ...item });
      }
    }
    if (index >= items.length) {
      index = Math.max(0, items.length - 1);
    }
    renderSlides();
    updateControls();
  }

  function destroy(): void {
    observer?.disconnect();
    observer = null;
    root.replaceChildren();
  }

  renderSlides();
  updateControls();

  return Object.assign(root, { updateItems, destroy });
}