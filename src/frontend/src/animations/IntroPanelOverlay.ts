import anime from 'animejs';

import { delay, h, isReducedMotion } from '../components/dom.ts';
import { getRoster } from '../services/api.ts';
import { avatar } from '../components/Avatar.ts';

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

function panelContent(member: { displayName: string; avatarUrl: string; themeAccentHex?: string } | null): HTMLElement {
  const wrap = h('div', 'flex h-full flex-col items-center justify-center gap-2 p-4', '');
  if (member !== null) {
    wrap.append(
      avatar({
        src: member.avatarUrl,
        alt: `Portrait of ${member.displayName}`,
        className: 'w-24 h-24 shrink-0',
        accentHex: member.themeAccentHex,
      }),
      h('span', 'text-xs font-bold uppercase tracking-widest text-vb-frost', member.displayName),
    );
  } else {
    wrap.append(h('span', 'text-xs font-bold uppercase tracking-widest text-vb-silver', 'Bastion'));
  }
  return wrap;
}

export function createIntroPanelOverlay(): IntroPanelOverlay {
  const element = h(
    'div',
    'vb-motion-overlay fixed inset-0 z-[100] hidden overflow-hidden bg-black',
  );
  element.setAttribute('aria-hidden', 'true');

  const panels: HTMLElement[] = [];
  const panelClasses = [
    'vb-intro-panel border-x-4 border-black',
    'vb-intro-panel-alt border-x-4 border-black',
    'vb-intro-panel-right border-x-4 border-black',
  ];
  for (const panelClass of panelClasses) {
    const panel = h('div', `${panelClass} absolute inset-y-0 w-1/3 overflow-hidden`);
    panels.push(panel);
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

    // Resolve member art for the panels: Owner anchors the center panel.
    let center: { displayName: string; avatarUrl: string; themeAccentHex?: string } | null = null;
    const sides: ({ displayName: string; avatarUrl: string; themeAccentHex?: string } | null)[] = [null, null];
    try {
      const roster = await getRoster();
      const owner = roster.find((member) => member.organizationRole === 'OWNER');
      const others = roster.filter((member) => member.organizationRole !== 'OWNER');
      if (owner !== undefined) {
        center = {
          displayName: owner.displayName,
          avatarUrl: owner.avatarUrl,
          themeAccentHex: owner.themeAccentHex,
        };
      }
      const sideMembers = others.slice(0, 2);
      if (sideMembers.length > 0) {
        sides[0] = {
          displayName: sideMembers[0].displayName,
          avatarUrl: sideMembers[0].avatarUrl,
          themeAccentHex: sideMembers[0].themeAccentHex,
        };
      }
      if (sideMembers.length > 1) {
        sides[1] = {
          displayName: sideMembers[1].displayName,
          avatarUrl: sideMembers[1].avatarUrl,
          themeAccentHex: sideMembers[1].themeAccentHex,
        };
      }
    } catch {
      // API offline: fall back to styled placeholders.
    }

    panels[0].replaceChildren(panelContent(sides[0]));
    panels[1].replaceChildren(panelContent(center));
    panels[2].replaceChildren(panelContent(sides[1]));

    try {
      if (reduced) {
        return;
      }
      const travel = Math.max(window.innerWidth, 1);
      const easing = 'cubic-bezier(0.34, 1.56, 0.64, 1)'; // spring with overshoot
      const entries = panels.map((panel, index) => {
        const fromLeft = index % 2 === 0;
        const startX = fromLeft ? -travel : travel;
        return anime({
          targets: panel,
          translateX: [startX, 0],
          duration: 600,
          delay: index * 120,
          easing,
        }).finished;
      });
      const parallax = panels.map((panel, index) => {
        const drift = index % 2 === 0 ? 20 : -20;
        const inner = panel.firstElementChild;
        if (inner === null) {
          return Promise.resolve();
        }
        return anime({
          targets: inner,
          translateX: [drift, 0],
          duration: 750,
          delay: index * 120,
          easing,
        }).finished;
      });
      await Promise.all([...entries, ...parallax]);
      await delay(300);
      const exits = panels.map((panel, index) => {
        const toRight = index % 2 === 0;
        const endX = toRight ? travel : -travel;
        return anime({
          targets: panel,
          translateX: [0, endX],
          duration: 500,
          delay: index * 80,
          easing: 'cubic-bezier(0.64, 0, 0.34, 1)',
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
