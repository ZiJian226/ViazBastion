import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

export const aboutPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-4xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'About'),
      h(
        'p',
        'mt-6 leading-relaxed text-vb-muted',
        'ViazBastion is an unofficial fan hub built around a VTuber lead creator and a core support team of voice actors, artists, and co-op companions. This page tells the origin story of the community: how the team came together, and the camaraderie behind the broadcasts.',
      ),
      h(
        'p',
        'mt-4 leading-relaxed text-vb-muted',
        'Placeholder copy: full lore text is pulled from CMS/API content at runtime (seed data lives outside this codebase).',
      ),
    );
    return section;
  },
};
