// ViazBastion frontend security lint baseline (ESLint v9 flat config).
//
// Usage from src/frontend/ once the Vite app exists:
//   npm install -D eslint@^9 @eslint/js@^9 typescript-eslint eslint-plugin-security globals
//   npx eslint --config ../../docs/security/eslint.config.mjs .
//
// Keep the frontend package.json "lint" script pointed at this config so the
// pre-commit hook and .github/workflows/security.yml both enforce it:
//   "lint": "eslint --config ../../docs/security/eslint.config.mjs ."
//
// Type-aware rules expect src/frontend/tsconfig.json and require running ESLint
// from src/frontend/ so projectService can discover it.
import { createRequire } from 'node:module';

// This config lives outside src/frontend, so Node would otherwise resolve these
// bare imports relative to docs/security. Resolve them from the directory where
// ESLint runs (src/frontend) so the frontend's devDependencies are used.
const requireFromCwd = createRequire(import.meta.url);
const loadFromCwd = (id) => requireFromCwd(requireFromCwd.resolve(id, { paths: [process.cwd()] }));

const js = loadFromCwd('@eslint/js');
const globals = loadFromCwd('globals');
const security = loadFromCwd('eslint-plugin-security');
const tseslint = loadFromCwd('typescript-eslint');

const tsFiles = ['**/*.{ts,tsx}'];
const scriptFiles = ['**/*.{ts,tsx,js,mjs}'];

export default tseslint.config(
  {
    ignores: ['**/dist/**', '**/build/**', '**/coverage/**', '**/node_modules/**', '**/eslint.config.*'],
  },
  {
    files: scriptFiles,
    languageOptions: {
      ecmaVersion: 'latest',
      sourceType: 'module',
    },
  },
  js.configs.recommended,
  {
    files: ['**/*.{js,mjs}'],
    languageOptions: {
      globals: {
        ...globals.browser,
        ...globals.node,
      },
    },
  },
  ...tseslint.configs.strictTypeChecked.map((config) => ({
    ...config,
    files: tsFiles,
  })),
  {
    files: tsFiles,
    languageOptions: {
      parserOptions: {
        projectService: true,
        tsconfigRootDir: process.cwd(),
      },
    },
  },
  {
    files: scriptFiles,
    plugins: { security },
    rules: {
      ...security.configs.recommended.rules,
      'no-eval': 'error',
      'no-implied-eval': 'error',
      'no-new-func': 'error',
      'security/detect-non-literal-regexp': 'error',
      'security/detect-unsafe-regex': 'error',
    },
  },
);
