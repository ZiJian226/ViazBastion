import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

export const termsPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-4xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'Terms & Conditions'),
      h(
        'p',
        'mt-6 leading-relaxed text-vb-muted',
        'By submitting fan art you confirm you created the work or hold the rights to share it. Submissions remain hidden until Owner approval and may be removed at any time.',
      ),
      h(
        'p',
        'mt-4 leading-relaxed text-vb-muted',
        'Official model reference sheets are for non-commercial fan use unless otherwise stated. Commission showcases are informational only; availability, pricing, and deliverables are agreed directly with the creator.',
      ),
      h(
        'p',
        'mt-4 leading-relaxed text-vb-muted',
        'The ViazBastion hub is an unofficial fan project. All character, VTuber, and creator references belong to their respective owners and are used here for fan-watcher enjoyment only.',
      ),
    );
    return section;
  },
};
