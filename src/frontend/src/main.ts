import './style.css';

import { createCutInTransitionOverlay } from './animations/CutInTransitionOverlay.ts';
import { createIntroPanelOverlay } from './animations/IntroPanelOverlay.ts';
import { renderBottomBar } from './components/BottomBar.ts';
import { renderTopBar } from './components/TopBar.ts';
import { h } from './components/dom.ts';
import { createRouter } from './router.ts';
import { checkSession, getHealth } from './services/api.ts';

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

let isAuthenticated = false;

function renderShellHeader(currentPath: string): void {
  headerSlot.replaceChildren(
    renderTopBar({ currentPath, isAuthenticated }),
  );
}

// Real session check: `PUT /api/roster/me` only resolves for an
// authenticated (ACTIVE Personnel or Owner) session cookie.
async function refreshAuthState(pathname: string): Promise<void> {
  isAuthenticated = await checkSession();
  renderShellHeader(pathname);
}

const router = createRouter({
  pageRoot,
  intro,
  cutIn,
  onRouteRendered: (pathname) => {
    void refreshAuthState(pathname);
  },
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
void refreshAuthState(window.location.pathname);
void router.start();
