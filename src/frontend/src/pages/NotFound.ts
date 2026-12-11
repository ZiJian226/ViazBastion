import { h, link } from '../components/dom.ts';
import type { PageModule } from './page.ts';

export const notFoundPage: PageModule = {
  render() {
    const section = h('section', 'mx-auto max-w-4xl px-4 py-16');
    section.append(
      h('h1', 'text-4xl font-black', 'Page not found'),
      h('p', 'mt-4 text-vb-muted', 'The page you requested does not exist.'),
      link('/', 'Back to Home', 'mt-6 inline-block font-bold text-vb-accent'),
    );
    return section;
  },
};
