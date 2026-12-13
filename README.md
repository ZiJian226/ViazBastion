# ViazBastion

An unofficial organization web hub for a VTuber-led creative community: a public
showcase of the lead creator, a support team of voice actors, artists, and co-op
companions, and community fan works. It pairs a C++ REST API with an animated
single-page frontend, and is built to run on an Oracle Cloud Always Free VM
using an embedded SQLite database on a persistent volume.

The project uses generic role identifiers throughout its code and schemas —
`Owner`, `Staff`, `PublicViewer` — and keeps all creator/character content in
seed data and CMS records rather than in source.

- **Specification:** [`docs/SPEC.md`](docs/SPEC.md) — functional (`FR-1`–`FR-5`) and
  non-functional (`NFR-1`–`NFR-3`) requirements, data collections.
- **Architecture:** [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — topology, the
  C++ layered design, SQLite DDL, and sequence flows.

## Features

- **Roles & access:** `Owner` (full admin), `Staff` (self-managed profiles and
  commissions), `PublicViewer` (read-only + fan-art upload). Staff register via
  Google OAuth or email/password and stay pending until an Owner approves them.
- **Public pages:** home with live status and featured videos, staff directory and
  profiles, model-reference + fan-art gallery with moderated public uploads, a
  commissions showcase, and about/terms pages.
- **Motion design:** a first-visit intro animation (`NFR-1`, ZZZ-style 3-panel
  staggered wipe, gated by `sessionStorage`) and a global route transition
  (`NFR-2`, Persona 5-style 6-step torn-paper cut-in) on every navigation.

## Tech stack

| Layer          | Technology                                                                     |
| :------------- | :----------------------------------------------------------------------------- |
| Backend        | C++20 + [Drogon](https://github.com/drogonframework/drogon) 1.9.11 (REST/JSON) |
| Frontend       | TypeScript + Vite 6 + Tailwind CSS 4 + anime.js 3                              |
| Database       | SQLite 3 (embedded, direct C API) on a persistent volume                       |
| Object storage | Oracle Cloud Object Storage (S3-compatible, `ap-singapore-1`)                  |
| Auth           | Google OAuth 2.0 + email/password, HttpOnly JWT cookies                        |
| Email          | OCI SMTP                                                                       |
| Runtime        | Docker + Kubernetes (K3s) behind a Caddy reverse proxy (auto-TLS)              |

The backend follows a strict layered architecture — `Presentation` (Drogon
controllers/filters) → `Domain` (entities, use cases, ports) → `Datasource`
(SQLite, S3, SMTP adapters). The domain layer has no framework or SDK
dependencies.

## Repository layout

```text
docs/        SPEC.md, ARCHITECTURE.md, security/ (shared ESLint config)
src/backend/  C++20 Drogon API (presentation / domain / datasource)
src/frontend/ Vite + TypeScript SPA (components, pages, animations, services)
deploy/       Docker images, Kubernetes manifests, Caddy ingress (see deploy/README.md)
scripts/      setup-hooks.ps1 and the tracked pre-commit hook
.github/      security CI (gitleaks, Semgrep, cppcheck, npm audit, Trivy)
```

## Prerequisites

- [Docker](https://www.docker.com/products/docker-desktop/) (the simplest path —
  no local C++ toolchain needed).
- For local frontend work: Node.js 22+ and npm.
- For a native backend build: CMake 3.16+, a C++20 compiler, and Drogon with its
  dependencies (jsoncpp, OpenSSL, zlib, c-ares, brotli, uuid). On Windows,
  [vcpkg](https://github.com/microsoft/vcpkg) can provide Drogon.
- [gitleaks](https://github.com/gitleaks/gitleaks) on `PATH` — the pre-commit hook
  requires it.

## Setup

```bash
git clone https://github.com/ZiJian226/ViazBastion.git
cd ViazBastion
cp .env.example .env    # then fill in real values; .env is gitignored
```

Install the Git pre-commit hook (gitleaks secret scan + frontend lint). On
Windows PowerShell:

```powershell
pwsh ./scripts/setup-hooks.ps1
```

> This repository uses the tracked hook in `scripts/hooks/pre-commit`. Do **not**
> run `pre-commit install` (the pre-commit framework): its hook fails on native
> Windows and overwrites this one. Re-run `setup-hooks.ps1` to restore it.

Configuration comes entirely from environment variables (see `.env.example` and
[`docs/SPEC.md` §3](docs/SPEC.md)). Never commit `.env`, OCI OCIDs, S3 keys, OAuth
secrets, or SMTP passwords.

## Running locally

### Backend (Docker)

```bash
docker build -f deploy/docker/backend.Dockerfile -t viazbastion-backend .
docker run --rm -p 8080:8080 viazbastion-backend
curl http://127.0.0.1:8080/api/health   # -> {"status":"ok"}
```

The backend opens the SQLite file at `DATABASE_PATH` (default `./viazbastion.db`),
creating the parent directory if needed. The run above keeps the database inside
the container, so it is discarded on exit. To persist it, mount a writable volume
and point `DATABASE_PATH` at it — this mirrors the Kubernetes PVC in
`deploy/k8s/db-pvc.yaml`:

```bash
docker run --rm -p 8080:8080 -v "$(pwd)/data:/data" \
  -e DATABASE_PATH=/data/viazbastion.db viazbastion-backend
```

### Frontend (dev server)

```bash
cd src/frontend
npm install
npm run dev        # Vite dev server
npm run build      # type-check + production build to dist/
npm run lint       # ESLint security baseline (docs/security/eslint.config.mjs)
```

### Full stack behind the ingress

Build both images, then run the backend and frontend on a shared Docker network
with a Caddy ingress that routes `/api/*` to the backend and everything else to
the frontend SPA. This mirrors the production routing in
`deploy/k8s/caddy-ingress.yaml` without needing a cluster. For the real
Kubernetes deployment, see **[`deploy/README.md`](deploy/README.md)**.

## Testing & security

```bash
npm --prefix src/frontend run lint      # frontend lint
# backend: build the Docker image (above); it compiles with warnings-as-errors flags
```

CI (`.github/workflows/security.yml`) runs gitleaks, Semgrep, cppcheck, `npm
audit`, and Trivy on every push and pull request. Language-specific scans activate
automatically once the matching sources or lockfiles exist.

## Branching model

Feature work is never committed directly to `main`.

- `main` — stable, release-ready snapshots; promoted from `dev` after review.
- `dev` — integration branch where feature branches merge and are tested together.
- Feature / infra branches, always cut from an up-to-date `dev`:
  `feat/frontend-<topic>`, `feat/backend-<topic>`, `infra/<topic>`,
  `docs/<topic>`, `fix/<topic>`.

Commits use Conventional Commit messages (`feat(frontend): …`, `fix(backend): …`,
`infra(ci): …`, `docs: …`). See [`AGENTS.md`](AGENTS.md) for the full contributor
and multi-agent protocol.

## License

No license has been declared yet. Until one is added, all rights are reserved.
