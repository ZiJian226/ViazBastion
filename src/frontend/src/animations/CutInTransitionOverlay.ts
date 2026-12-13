import anime from 'animejs';

import { h, isReducedMotion } from '../components/dom.ts';

/**
 * NFR-2: Persona 5-style cut-in on every route change (exact 6 steps):
 *   1. Cut-In Reveal    - jagged torn-paper SVG <clipPath> slit wipes open L->R,
 *                         eyes graphic drifts with horizontal parallax.
 *   2. Backdrop Expansion - black backdrop expands from horizontal center line.
 *   3. Route Swap       - DOM route swaps while the viewport is fully masked.
 *   4. Backdrop Collapse  - backdrop collapses back to the center line.
 *   5. Cut-In Exit      - torn-paper cut-in wipes closed L->R.
 *   6. Interactive Ready  - pointer events unlock on the revealed page.
 *
 * The eye graphic is a `<video muted playsinline>` picked at random from the
 * candidate clips (default: 5 placeholder clips; swap in `cutInEyesUrl` via
 * `setEyeClipCandidates` once Object Storage assets are available). A static
 * SVG placeholder eye is the fallback when video is blocked or unavailable.
 */
export interface CutInTransitionOverlay {
  element: HTMLElement;
  run(swapRoute: () => void | Promise<void>): Promise<void>;
  setEyeClipCandidates(urls: string[]): void;
}

const SVG_NS = 'http://www.w3.org/2000/svg';
const CLIP_ID = 'vb-cutin-clip';

export const DEFAULT_EYE_CLIPS: readonly string[] = [
  '/assets/cutin-eyes/placeholder-1.mp4',
  '/assets/cutin-eyes/placeholder-2.mp4',
  '/assets/cutin-eyes/placeholder-3.mp4',
  '/assets/cutin-eyes/placeholder-4.mp4',
  '/assets/cutin-eyes/placeholder-5.mp4',
];

let eyeClipCandidates: string[] = [...DEFAULT_EYE_CLIPS];

export function setEyeClipCandidates(urls: string[]): void {
  eyeClipCandidates = [...DEFAULT_EYE_CLIPS, ...urls.filter((url) => url !== '')];
}

function randomCandidate(): string | null {
  if (eyeClipCandidates.length === 0) {
    return null;
  }
  return eyeClipCandidates[Math.floor(Math.random() * eyeClipCandidates.length)] ?? null;
}

function tornSlitPoints(): string {
  // Jagged diagonal band across the middle of the 100x100 viewBox.
  return [
    '0,38', '12,45', '25,36', '40,45', '58,37', '72,44', '88,38', '100,43',
    '100,61', '88,56', '70,64', '54,55', '38,63', '22,56', '10,62', '0,57',
  ].join(' ');
}

function buildSlitSvg(): { svg: SVGSVGElement; group: SVGGElement } {
  const svg = document.createElementNS(SVG_NS, 'svg');
  svg.setAttribute('viewBox', '0 0 100 100');
  svg.setAttribute('preserveAspectRatio', 'none');
  svg.setAttribute('class', 'h-full w-full');
  svg.setAttribute('aria-hidden', 'true');

  const defs = document.createElementNS(SVG_NS, 'defs');
  const clipPath = document.createElementNS(SVG_NS, 'clipPath');
  clipPath.setAttribute('id', CLIP_ID);
  const polygon = document.createElementNS(SVG_NS, 'polygon');
  polygon.setAttribute('points', tornSlitPoints());
  clipPath.append(polygon);
  defs.append(clipPath);
  svg.append(defs);

  const group = document.createElementNS(SVG_NS, 'g');
  group.setAttribute('clip-path', `url(#${CLIP_ID})`);
  svg.append(group);
  return { svg, group };
}

function drawPlaceholderEyes(group: SVGGElement): void {
  const crimson = getComputedStyle(document.documentElement)
    .getPropertyValue('--vb-accent')
    .trim() || '#B01C1C';
  const band = document.createElementNS(SVG_NS, 'rect');
  band.setAttribute('x', '0');
  band.setAttribute('y', '30');
  band.setAttribute('width', '100');
  band.setAttribute('height', '40');
  band.setAttribute('fill', crimson);
  group.append(band);

  for (const centerX of ['38', '62']) {
    const sclera = document.createElementNS(SVG_NS, 'path');
    sclera.setAttribute(
      'd',
      `M ${centerX} 50 m -9 0 a 9 4.5 0 1 0 18 0 a 9 4.5 0 1 0 -18 0`,
    );
    sclera.setAttribute('fill', '#f2f2f2');
    group.append(sclera);
    const iris = document.createElementNS(SVG_NS, 'circle');
    iris.setAttribute('cx', centerX);
    iris.setAttribute('cy', '50');
    iris.setAttribute('r', '2.6');
    iris.setAttribute('fill', '#121218');
    group.append(iris);
  }
}

export function createCutInTransitionOverlay(): CutInTransitionOverlay {
  const element = h('div', 'vb-motion-overlay fixed inset-0 z-[90] hidden');
  element.setAttribute('aria-hidden', 'true');

  const backdrop = h('div', 'absolute inset-0 bg-black');
  backdrop.style.transformOrigin = '50% 50%';
  backdrop.style.transform = 'scaleY(0)';
  element.append(backdrop);

  const { svg, group } = buildSlitSvg();
  const eyesLayer = h('div', 'absolute inset-0');
  eyesLayer.style.clipPath = 'inset(0% 100% 0% 0%)';
  eyesLayer.append(svg);
  element.append(eyesLayer);

  let active: Promise<void> | null = null;

  function showPlaceholder(): void {
    while (group.firstElementChild !== null) {
      group.removeChild(group.firstElementChild);
    }
    drawPlaceholderEyes(group);
  }

  async function runSequence(swapRoute: () => void | Promise<void>): Promise<void> {
    const reduced = isReducedMotion();
    const wipeMs = reduced ? 1 : 420;
    const backdropMs = reduced ? 1 : 340;

    element.classList.remove('hidden');
    element.style.pointerEvents = 'auto';
    document.documentElement.classList.add('vb-cutin-active');
    backdrop.style.transform = 'scaleY(0)';
    eyesLayer.style.clipPath = 'inset(0% 100% 0% 0%)';
    showPlaceholder();

    try {
      // Step 1: Cut-In Reveal (L->R slit open + eyes parallax drift).
      const candidate = reduced ? null : randomCandidate();
      if (candidate !== null) {
        const video = document.createElement('video');
        video.muted = true;
        video.playsInline = true;
        video.src = candidate;
        video.setAttribute('aria-label', 'Cut-in eyes');
        video.className = 'h-full w-full';
        video.style.clipPath = `url(#${CLIP_ID})`;
        video.style.display = 'block';
        video.onerror = () => {
          showPlaceholder();
        };
        while (group.firstElementChild !== null) {
          group.removeChild(group.firstElementChild);
        }
        group.append(video);
        void video.play().catch(() => {
          // Autoplay blocked: placeholder remains.
        });
      }

      await Promise.all([
        anime({
          targets: eyesLayer,
          clipPath: ['inset(0% 100% 0% 0%)', 'inset(0% 0% 0% 0%)'],
          duration: wipeMs,
          easing: 'easeInOutQuad',
        }).finished,
        anime({
          targets: svg,
          translateX: [-14, 0],
          duration: wipeMs,
          easing: 'easeOutQuad',
        }).finished,
      ]);

      // Step 2: Backdrop Expansion (from the horizontal center line).
      await anime({
        targets: backdrop,
        scaleY: [0, 1],
        duration: backdropMs,
        easing: 'easeInOutQuad',
      }).finished;

      // Step 3: Route Swap (viewport fully masked).
      await swapRoute();

      // Step 4: Backdrop Collapse (to the horizontal center line).
      await anime({
        targets: backdrop,
        scaleY: [1, 0],
        duration: backdropMs,
        easing: 'easeInOutQuad',
      }).finished;

      // Step 5: Cut-In Exit (L->R wipe closed).
      await anime({
        targets: eyesLayer,
        clipPath: ['inset(0% 0% 0% 0%)', 'inset(0% 0% 0% 100%)'],
        duration: wipeMs,
        easing: 'easeInOutQuad',
      }).finished;
    } finally {
      // Step 6: Interactive Ready — unlock pointer events.
      element.classList.add('hidden');
      element.style.pointerEvents = 'none';
      document.documentElement.classList.remove('vb-cutin-active');
      showPlaceholder();
      active = null;
    }
  }

  return {
    element,
    setEyeClipCandidates,
    run(swapRoute: () => void | Promise<void>): Promise<void> {
      active ??= runSequence(swapRoute);
      return active;
    },
  };
}
