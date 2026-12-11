import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

/**
 * Login placeholder. The backend exposes Google OAuth only
 * (`POST /api/auth/login/google`); the redirect/token exchange wiring
 * lands with the auth milestone. No account can be created here:
 * prospective Staff use `/register` and await Owner approval (FR-1.2).
 */
export const loginPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-md px-4 py-16');
    section.append(
      h('h1', 'text-3xl font-black', 'Login'),
      h(
        'p',
        'mt-3 text-sm text-vb-muted',
        'For Owner and approved Staff accounts via Google OAuth 2.0. Sessions use HttpOnly JWT cookies.',
      ),
    );
    const form = h('form', 'mt-6 space-y-4', '');
    const googleButton = h(
      'button',
      'w-full rounded bg-vb-accent px-5 py-3 font-bold text-white',
      'Continue with Google',
    );
    googleButton.type = 'submit';
    const status = h('p', 'text-sm text-vb-muted', '');
    form.append(googleButton, status);
    form.addEventListener('submit', (event) => {
      event.preventDefault();
      status.textContent =
        'Google sign-in is wired to POST /api/auth/login/google in the auth milestone.';
    });
    section.append(
      form,
      link(
        '/register',
        'Register as Staff (Owner approval required)',
        'mt-6 inline-block text-sm text-vb-accent underline',
      ),
    );
    return section;
  },
};
