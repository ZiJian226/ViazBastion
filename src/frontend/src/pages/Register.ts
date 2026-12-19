import { ApiError, registerPersonnel } from '../services/api.ts';
import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

/** FR-1.2/FR-1.3: prospective Personnel register here and stay PENDING until Owner approval. */
export const registerPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-md px-4 py-16');
    section.append(
      h('h1', 'text-3xl font-black', 'Register as Personnel'),
      h(
        'p',
        'mt-3 text-sm text-vb-muted',
        'PublicViewer accounts cannot be created. New Personnel registrations require Owner approval before login is allowed.',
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
    passwordInput.autocomplete = 'new-password';
    const submit = h(
      'button',
      'w-full rounded bg-vb-accent px-5 py-2 font-bold text-white',
      'Submit registration',
    );
    submit.type = 'submit';
    const status = h('p', 'text-sm text-vb-muted', '');
    form.append(emailInput, passwordInput, submit, status);
    form.addEventListener('submit', (event) => {
      event.preventDefault();
      void (async () => {
        const email = emailInput.value.trim();
        const password = passwordInput.value;
        if (email === '' || password === '') {
          status.textContent = 'Email and password are required.';
          return;
        }
        try {
          await registerPersonnel({ email, password });
          status.textContent =
            'Registration received. Awaiting Owner approval before you can log in.';
          form.reset();
        } catch (error) {
          if (error instanceof ApiError) {
            status.textContent = `Registration failed: ${error.message}`;
          } else {
            status.textContent =
              'Registration failed (API offline or rejected). Try again later.';
          }
        }
      })();
    });
    section.append(form);
    return section;
  },
};
