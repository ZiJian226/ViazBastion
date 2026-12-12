import anime from 'animejs';

import { delay, h, isReducedMotion } from '../components/dom.ts';

/** NFR-1: ZZZ-style 3-panel staggered diagonal wipe, once per browser session. */
export const INTRO_SEEN_KEY = 'vb_intro_seen';

export interface IntroPanelOverlay {
  element: HTMLElement;
  shouldPlay(pathname: string): boolean;
  play(): Promise<void>;
}

function hasSeenIntro(): boolean {
  try {
    return window.sessionStorage.getItem(INTRO_SEEN_KEY) !== null;
  } catch {
    return true;
  }
}

function markIntroSeen(): void {
  try {
    window.sessionStorage.setItem(INTRO_SEEN_KEY, '1');
  } catch {
    // sessionStorage unavailable (blocked cookies/storage): skip silently.
  }
}

export function createIntroPanelOverlay(): IntroPanelOverlay {
  const element = h(
    'div',
    'vb-motion-overlay fixed inset-0 z-[100] hidden overflow-hidden bg-black',
  );
  element.setAttribute('aria-hidden', 'true');

  const panels: HTMLElement[] = [];
  const inners: HTMLElement[] = [];
  const panelClasses = [
    'vb-intro-panel bg-vb-accent',
    'vb-intro-panel-alt bg-vb-surface-2',
    'vb-intro-panel-right bg-vb-accent-strong',
  ];
  for (const panelClass of panelClasses) {
    const panel = h('div', `${panelClass} absolute inset-y-0 w-1/3 border-x-4 border-black`);
    const inner = h(
      'div',
      'flex h-full items-center justify-center text-2xl font-black tracking-widest text-white',
      'ViazBastion',
    );
    panel.append(inner);
    panels.push(panel);
    inners.push(inner);
    element.append(panel);
  }
  // Diagonal offsets so the panels overlap into one slanted wipe.
  panels.forEach((panel, index) => {
    panel.style.left = `${String(index * 33)}%`;
    panel.style.width = '36%';
  });

  let playing = false;

  async function play(): Promise<void> {
    if (playing) {
      return;
    }
    playing = true;
    const reduced = isReducedMotion();
    element.classList.remove('hidden');
    element.style.pointerEvents = 'auto';
    try {
      if (reduced) {
        return;
      }
      const travel = Math.max(window.innerWidth, 1);
      const entries = panels.map((panel, index) => {
        const fromLeft = index % 2 === 0;
        const startX = fromLeft ? -travel : travel;
        return anime({
          targets: panel,
          translateX: [startX, 0],
          duration: 550,
          delay: index * 110,
          easing: 'easeOutExpo',
        }).finished;
      });
      const parallax = inners.map((inner, index) => {
        const drift = index % 2 === 0 ? 18 : -18;
        return anime({
          targets: inner,
          translateX: [drift, 0],
          duration: 700,
          delay: index * 110,
          easing: 'easeOutExpo',
        }).finished;
      });
      await Promise.all([...entries, ...parallax]);
      await delay(280);
      const exits = panels.map((panel, index) => {
        const toRight = index % 2 === 0;
        const endX = toRight ? travel : -travel;
        return anime({
          targets: panel,
          translateX: [0, endX],
          duration: 450,
          delay: index * 70,
          easing: 'easeInExpo',
        }).finished;
      });
      await Promise.all(exits);
    } finally {
      markIntroSeen();
      element.classList.add('hidden');
      element.style.pointerEvents = 'none';
      playing = false;
    }
  }

  return {
    element,
    shouldPlay(pathname: string): boolean {
      return pathname === '/' && !hasSeenIntro();
    },
    play,
  };
}
