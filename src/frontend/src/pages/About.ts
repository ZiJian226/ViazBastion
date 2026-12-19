import { h } from '../components/dom.ts';
import type { PageModule } from './page.ts';

export const aboutPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-4xl px-4 py-12');
    section.append(
      h('h1', 'text-4xl font-black', 'About'),
      h('p', 'mt-6 leading-relaxed text-vb-muted', 'ViazBastion is an unofficial fan hub built around a VTuber lead creator and a core support team of voice actors, artists, and co-op companions.'),
      h(
        'p',
        'mt-4 leading-relaxed text-vb-muted',
        'The community began with a single creator: the Wolf from the North, born beneath a blood moon and marked by a fractured divine seal. From that obsidian-stone sanctuary, a small team of Personnel joined — voice actors, illustrators, and co-op companions — to deliver character dubs, gothic portraits, and cut-in eye banners, together with the fans who watch, submit, and commission.',
      ),
      h(
        'p',
        'mt-4 leading-relaxed text-vb-muted',
        'Everything here is fan-made and unofficial; the team and creator share the work, and the camaraderie behind the broadcasts is the point.',
      ),
    );
    return section;
  },
};
