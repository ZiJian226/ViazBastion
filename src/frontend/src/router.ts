import { aboutPage } from './pages/About.ts';
import { commissionsPage } from './pages/Commissions.ts';
import { dashboardPage } from './pages/Dashboard.ts';
import { galleryPage } from './pages/Gallery.ts';
import { homePage } from './pages/Home.ts';
import { loginPage } from './pages/Login.ts';
import { notFoundPage } from './pages/NotFound.ts';
import { registerPage } from './pages/Register.ts';
import { personnelPage } from './pages/Personnel.ts';
import { personnelProfilePage } from './pages/PersonnelProfile.ts';
import { termsPage } from './pages/Terms.ts';
import type { PageModule, RouteParams } from './pages/page.ts';
import type { CutInTransitionOverlay } from './animations/CutInTransitionOverlay.ts';
import type { IntroPanelOverlay } from './animations/IntroPanelOverlay.ts';

export interface RouterOptions {
  pageRoot: HTMLElement;
  intro: IntroPanelOverlay;
  cutIn: CutInTransitionOverlay;
  onRouteRendered(pathname: string): void;
}

export interface Router {
  start(): Promise<void>;
  navigate(to: string): Promise<void>;
}

function matchRoute(pathname: string): { page: PageModule; params: RouteParams } {
  const params: RouteParams = { pathname };
  if (pathname === '/') {
    return { page: homePage, params };
  }
  if (pathname === '/personnel') {
    return { page: personnelPage, params };
  }
  if (pathname.startsWith('/personnel/')) {
    const slugPart = pathname.slice('/personnel/'.length).split('/')[0] ?? '';
    if (slugPart !== '') {
      params.slug = decodeURIComponent(slugPart);
      return { page: personnelProfilePage, params };
    }
  }
  if (pathname === '/gallery') {
    return { page: galleryPage, params };
  }
  if (pathname === '/commissions') {
    return { page: commissionsPage, params };
  }
  if (pathname === '/about') {
    return { page: aboutPage, params };
  }
  if (pathname === '/terms') {
    return { page: termsPage, params };
  }
  if (pathname === '/login') {
    return { page: loginPage, params };
  }
  if (pathname === '/register') {
    return { page: registerPage, params };
  }
  if (pathname === '/dashboard') {
    return { page: dashboardPage, params };
  }
  return { page: notFoundPage, params };
}

/** Legacy `/staff/*` URLs are redirected to `/personnel/*` so old links never 404. */
function canonicalPath(pathname: string): string {
  if (pathname === '/staff') return '/personnel';
  if (pathname.startsWith('/staff/')) return '/personnel' + pathname.slice('/staff'.length);
  return pathname;
}

export function createRouter(options: RouterOptions): Router {
  let transitioning = false;

  function renderRoute(pathname: string): void {
    const { page, params } = matchRoute(pathname);
    const view = page.render(params);
    options.pageRoot.replaceChildren(view);
    window.scrollTo(0, 0);
    options.onRouteRendered(pathname);
    if (page.mount !== undefined) {
      void page.mount(view, params).catch((error: unknown) => {
        console.warn('Page mount failed', error);
      });
    }
  }

  async function transitionTo(pathname: string): Promise<void> {
    if (transitioning) {
      return;
    }
    transitioning = true;
    options.pageRoot.style.pointerEvents = 'none';
    options.pageRoot.setAttribute('aria-busy', 'true');
    try {
      // NFR-2 steps 1-6 run inside CutInTransitionOverlay.run();
      // the route swap is its Step 3 and pointer unlock is its Step 6.
      await options.cutIn.run(() => {
        renderRoute(pathname);
      });
    } finally {
      options.pageRoot.style.pointerEvents = '';
      options.pageRoot.removeAttribute('aria-busy');
      transitioning = false;
    }
  }

  async function navigate(to: string): Promise<void> {
    const url = new URL(to, window.location.origin);
    const pathname = canonicalPath(url.pathname);
    if (pathname === window.location.pathname && !transitioning) {
      return;
    }
    window.history.pushState(null, '', `${pathname}${url.search}`);
    await transitionTo(pathname);
  }

  async function start(): Promise<void> {
    const url = new URL(window.location.href);
    const pathname = canonicalPath(url.pathname);
    if (pathname !== url.pathname) {
      url.pathname = pathname;
      window.history.replaceState(null, '', `${url.pathname}${url.search}`);
    }
    renderRoute(pathname);
    if (options.intro.shouldPlay(pathname)) {
      await options.intro.play();
    }
  }

  window.addEventListener('popstate', () => {
    void transitionTo(canonicalPath(window.location.pathname));
  });

  document.addEventListener('click', (event) => {
    if (
      event.defaultPrevented ||
      event.button !== 0 ||
      event.ctrlKey ||
      event.metaKey ||
      event.shiftKey ||
      event.altKey
    ) {
      return;
    }
    const target = event.target;
    if (!(target instanceof HTMLElement)) {
      return;
    }
    const anchor = target.closest('a');
    if (anchor === null || anchor.target === '_blank' || anchor.hasAttribute('download')) {
      return;
    }
    const url = new URL(anchor.href, window.location.origin);
    if (url.origin !== window.location.origin) {
      return;
    }
    event.preventDefault();
    void navigate(`${url.pathname}${url.search}`);
  });

  return { start, navigate };
}
