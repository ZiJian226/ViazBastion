import { ApiError, loginWithGoogle, loginWithPassword } from '../services/api.ts';
import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

export const loginPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-md px-4 py-16');
    section.append(
      h('h1', 'text-3xl font-black', 'Login'),
      h(
        'p',
        'mt-3 text-sm text-vb-muted',
        'Sign in with email (Owner and approved Personnel accounts) or continue with Google OAuth 2.0. Sessions use HttpOnly JWT cookies.',
      ),
    );

    const form = h('form', 'mt-6 space-y-4', '');
    const emailInput = h(
      'input',
      'w-full rounded border border-vb-border bg-vb-surface px-3 py-2',
    );
    emailInput.type = 'email';
    emailInput.name = 'email';
    emailInput.placeholder = 'Email';
    emailInput.required = true;
    emailInput.autocomplete = 'email';
    const passwordInput = h(
      'input',
      'w-full rounded border border-vb-border bg-vb-surface px-3 py-2',
    );
    passwordInput.type = 'password';
    passwordInput.name = 'password';
    passwordInput.placeholder = 'Password';
    passwordInput.required = true;
    passwordInput.autocomplete = 'current-password';
    const emailButton = h(
      'button',
      'w-full rounded bg-vb-accent px-5 py-2 font-bold text-white',
      'Sign in with email',
    );
    emailButton.type = 'submit';
    const emailStatus = h('p', 'text-sm text-vb-muted', '');
    form.append(emailInput, passwordInput, emailButton, emailStatus);
    form.addEventListener('submit', (event) => {
      event.preventDefault();
      void (async () => {
        const email = emailInput.value.trim();
        const password = passwordInput.value;
        if (email === '' || password === '') {
          emailStatus.textContent = 'Email and password are required.';
          return;
        }
        try {
          await loginWithPassword({ email, password });
          emailStatus.textContent =
            'Signed in with email. Use the account icon to reach your dashboard.';
        } catch (error) {
          if (error instanceof ApiError) {
            emailStatus.textContent = `Sign-in failed: ${error.message}`;
          } else {
            emailStatus.textContent = 'Sign-in failed (API offline). Try again later.';
          }
        }
      })();
    });

    const googleForm = h('form', 'mt-6 space-y-4', '');
    const idTokenInput = h(
      'input',
      'w-full rounded border border-vb-border bg-vb-surface px-3 py-2',
    );
    idTokenInput.type = 'text';
    idTokenInput.name = 'id_token';
    idTokenInput.placeholder = 'Google ID token';
    idTokenInput.required = true;
    const googleButton = h(
      'button',
      'w-full rounded bg-vb-accent px-5 py-2 font-bold text-white',
      'Continue with Google',
    );
    googleButton.type = 'submit';
    const googleStatus = h('p', 'text-sm text-vb-muted', '');
    googleForm.append(idTokenInput, googleButton, googleStatus);
    googleForm.addEventListener('submit', (event) => {
      event.preventDefault();
      void (async () => {
        const idToken = idTokenInput.value.trim();
        if (idToken === '') {
          googleStatus.textContent = 'Google ID token is required.';
          return;
        }
        try {
          await loginWithGoogle({ id_token: idToken });
          googleStatus.textContent =
            'Signed in via Google. Use the account icon to reach your dashboard.';
        } catch (error) {
          if (error instanceof ApiError) {
            googleStatus.textContent = `Google sign-in failed: ${error.message}`;
          } else {
            googleStatus.textContent = 'Google sign-in failed (API offline). Try again later.';
          }
        }
      })();
    });

    section.append(form, googleForm, link(
      '/register',
      'Register as Personnel (Owner approval required)',
      'mt-6 inline-block text-sm text-vb-accent underline',
    ));
    return section;
  },
};
