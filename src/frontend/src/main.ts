import './style.css';

import { createCutInTransitionOverlay } from './animations/CutInTransitionOverlay.ts';
import { createIntroPanelOverlay } from './animations/IntroPanelOverlay.ts';
import { renderBottomBar } from './components/BottomBar.ts';
import { renderTopBar } from './components/TopBar.ts';
import { h } from './components/dom.ts';
import { createRouter } from './router.ts';
import { getHealth } from './services/api.ts';

const rootElement = document.getElementById('root');
if (rootElement === null) {
  throw new Error('Missing #root element in index.html');
}

const shell = h('div', 'flex min-h-screen flex-col', '');
const headerSlot = h('div', '', '');
const pageRoot = h('main', 'flex-1', '');
pageRoot.id = 'page';
const footer = renderBottomBar();
shell.append(headerSlot, pageRoot, footer);
rootElement.append(shell);

const intro = createIntroPanelOverlay();
const cutIn = createCutInTransitionOverlay();
rootElement.append(intro.element, cutIn.element);

// No session endpoint exists yet (`/api/auth/me` is not scaffolded in the
// backend), so the TopBar account icon starts unauthenticated (-> /login)
// and flips to /dashboard once an authenticated session check is wired.
const isAuthenticated = false;

function renderShellHeader(currentPath: string): void {
  headerSlot.replaceChildren(
    renderTopBar({ currentPath, isAuthenticated }),
  );
}

const router = createRouter({
  pageRoot,
  intro,
  cutIn,
  onRouteRendered: renderShellHeader,
});

function refreshHealthStatus(): void {
  const statusLine = footer.querySelector<HTMLElement>('footer p:last-child');
  void getHealth()
    .then((health) => {
      if (statusLine !== null) {
        statusLine.textContent = `API status: ${health.status}`;
      }
    })
    .catch(() => {
      if (statusLine !== null) {
        statusLine.textContent = 'API status: offline (backend unreachable)';
      }
    });
}

refreshHealthStatus();
void router.start();
