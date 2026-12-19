# ViazBastion — Software Requirements & Architecture Specification

> **Agent Instructions:** Consult the project's local, non-committed lore/brand inputs (if present) before generating UI copy, color themes, or database seed fixtures. Keep all architectural code, database schemas, and documentation strictly using generic role identifiers (`Owner`, `Staff`, `PublicViewer`).

---

## 1. System Overview & Actor Roles

**ViazBastion** is an unofficial organization web hub showcasing a lead VTuber, a core support team of voice actors, artists, and co-op companions, and community fan works.

| Generic Role     | Domain Responsibilities                                                                                                                                                | Access Level                                 |
| :--------------- | :--------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :------------------------------------------- |
| **Owner**        | Lead creator (seeded by default). Full administrative authority over all profiles, accounts, registration approvals, fan-art moderation, and global UI/theme settings. | Full Admin CRUD (`OWNER`)                    |
| **Staff**        | Core support members (Voice Actors, Illustrators, Co-Op/Ops). Manage their own profile details, commission availability, and showcase links.                           | Authenticated Self-Management (`STAFF`)      |
| **PublicViewer** | Unauthenticated fans and visitors. Browse public pages, view live/video highlights, explore commission showcases, and submit fan-art for Owner approval.               | Read-Only + Public Fan-Art Upload (`PUBLIC`) |

---

## 2. Technology Stack & Infrastructure (Free-Tier Optimized)

- **Backend Framework:** **C++20 with Drogon** (RESTful JSON API, JWT/OAuth verification, S3 presigned URL generation, SQLite data access via the direct `sqlite3` C API — Drogon's ORM is disabled at build time).
- **Frontend Stack:** Decoupled SPA (**TypeScript + Vite + Tailwind CSS + AnimeJS**) served as static assets or via reverse proxy, consuming JSON from the Drogon C++ backend.
- **Animation Engine:** **AnimeJS** (driving the initial ZZZ-style staggered panel intro and global Persona 5-style cut-in page transitions).
- **Containerization & Orchestration:** **Docker + Kubernetes (K3s / lightweight K8s)** on **Oracle Cloud Always Free VM** for high-resilience container orchestration.
- **Reverse Proxy & TLS:** **Caddy** configured with **No-IP Free Dynamic DNS** (`viazbastion.ddns.net`) and automated Let's Encrypt HTTPS.
- **Database:** **SQLite** (embedded, single-file) for storage of users, profiles, commission showcases, and fan-art metadata. The database file lives on a **persistent volume** (Kubernetes PVC / Docker named volume), never inside the container image, so data survives pod restarts and image redeploys. Accessed via the **direct `sqlite3` C API** (the runtime image builds Drogon with `-DBUILD_SQLITE=OFF`, so Drogon's ORM is not used); the Datasource layer owns all SQL, parameterized bindings, and the WAL + `foreign_keys` pragmas.
- **Object Storage:** **Oracle Cloud Object Storage (S3-Compatible API)** in `ap-singapore-1` for VTuber model references, character cut-in assets, and approved fan-art.
- **Email / Notifications:** **Oracle Cloud Infrastructure (OCI) SMTP** (`oraclecloud.com`) for account approval and password reset emails.
- **Authentication:** **Google OAuth 2.0** + local email/password fallback with HttpOnly secure JWT cookies.

---

## 3. Environment & Reused Cloud Configuration (`.env.example`)

_(Populate actual credentials in gitignored `.env` / Kubernetes Secrets—never commit live secrets to Git.)_

```env
# App & Reverse Proxy
APP_URL=https://<your-host>.ddns.net
CADDY_HOST=<your-host>.ddns.net
CADDY_EMAIL=<letsencrypt-contact-email>

# Database (SQLite, single file on a persistent volume)
# In containers this path MUST point inside a mounted persistent volume
# (K8s PVC / Docker named volume), e.g. /data/viazbastion.db — never a path
# inside the image, or data is lost on redeploy.
DATABASE_PATH=/data/viazbastion.db

# Oracle Object Storage (S3-Compatible) — still used for image/media assets
OBJECT_STORAGE_REGION=<region>
OBJECT_STORAGE_NAMESPACE=<tenancy-namespace>
OBJECT_STORAGE_BUCKET=<media-bucket-name>
# Endpoint form: https://<namespace>.compat.objectstorage.<region>.oraclecloud.com
OBJECT_STORAGE_ENDPOINT=https://<namespace>.compat.objectstorage.<region>.oraclecloud.com
OBJECT_STORAGE_ACCESS_KEY_ID=<access-key-id>
OBJECT_STORAGE_SECRET_ACCESS_KEY=<secret-access-key>

# Google OAuth 2.0
GOOGLE_CLIENT_ID=<google-client-id>
GOOGLE_CLIENT_SECRET=<google-client-secret>
GOOGLE_REDIRECT_URI=https://<your-host>.ddns.net/api/auth/login/google

# OCI SMTP Email Delivery (host is regional: smtp.email.<region>.oci.oraclecloud.com)
SMTP_HOST=smtp.email.ap-singapore-1.oci.oraclecloud.com
SMTP_PORT=587
SMTP_SECURE=false
SMTP_USER=<oci-smtp-user>
SMTP_PASSWORD=<oci-smtp-password>
EMAIL_FROM=<approved-sender-email>

# Auth & Bootstrap (JWT signing + first-boot Owner seed, FR-1.1 / FR-1.3)
JWT_SECRET=<64-char-random-hex>   # generate with `openssl rand -hex 32`
JWT_ISSUER=viazbastion
JWT_ACCESS_TTL=3600
OWNER_SEED_EMAIL=<owner-admin-email>
OWNER_SEED_PASSWORD=<strong-owner-password>   # hashed with Argon2id on first boot
```

## 4. Functional Requirements (FR)

### FR-1: Authentication & Registration (`Owner` & `Staff` Only)

- **FR-1.1 Default Owner Seeding:** On initial database setup, seed the primary `Owner` account by default.
- **FR-1.2 Restricted Self-Registration:** `PublicViewer`s cannot create accounts. Only prospective `Staff` members may submit a registration request (via **Google OAuth 2.0** or email/password).
- **FR-1.3 Owner Approval Gate:** Newly registered `Staff` accounts enter a `PENDING_APPROVAL` state and cannot log in until explicitly approved by the `Owner` in the management dashboard.

### FR-2: Role-Based Dashboards & Management

- **FR-2.1 Owner Master Dashboard:** Provides full CRUD access to:
  - **Account & Registry Management:** Approve or reject pending `Staff` registrations, activate or suspend accounts, and assign roles.
  - **Profiles Management:** Create, update, or reorder both the `Owner` profile and any `Staff` profile.
  - **Fan-Art Moderation:** Review, approve, feature, or reject fan-art submissions uploaded by `PublicViewer`s.
  - **WebApp Design Settings:** Configure site-wide theme accents, hero live-status banners, and featured TikTok video links.
- **FR-2.2 Staff Dashboard:** Allows authenticated `Staff` members to edit their own profile bio, avatar, social links, and commission availability/showcase items.

### FR-3: Navigation & Layout Shell

- **FR-3.1 Top Navigation Bar:** Inspired by the previous `StarMy` layout structure (updated with ViazBastion's custom shape language and color palette). Displays links **exclusively to Primary Pages**, plus a **Person Icon** on the trailing edge navigating to `/login` (or `/dashboard` when authenticated).
- **FR-3.2 Bottom Footer Bar:** Lists all **public Primary and Secondary pages** in an organized directory, strictly excluding `/login`, `/register`, and role-restricted dashboard or profile-edit routes.

### FR-4: Public Primary Pages

- **FR-4.1 Homepage (`/`):** Welcome hub highlighting the `Owner`'s current live stream status and embedded/featured TikTok videos from `https://tiktok.com`.
- **FR-4.2 Staff Directory & Profiles (`/staff` & `/staff/:slug`):** Grid listing all `Staff` members (with `Owner` highlight), linking to dedicated individual profile pages displaying lore, roles, and social links.
- **FR-4.3 Model Reference & Fan-Art Gallery (`/gallery`):**
  - Official VTuber model reference sheets (hosted in Oracle Object Storage).
  - Curated Fan-Art Highlight showcase plus a full filterable fan-art gallery grid.
  - Public Fan-Art Upload form allowing `PublicViewer`s to submit artwork (stored under a `PENDING` status until `Owner` approval).
- **FR-4.4 Commissions Showcase (`/commissions`):**
  - **Voice Acting Section:** Dedicated showcases for Voice Acting `Staff` (`https://tiktok.com` and `https://tiktok.com`), featuring embedded/linked TikTok voice reels and commission status/info.
  - **Illustration & Art Section:** Dedicated showcase for Artist `Staff` (`https://tiktok.com`), featuring TikTok art showcase videos and commission guidelines.

### FR-5: Public Secondary Pages

- **FR-5.1 About Page (`/about`):** Tells the origin story of how ViazBastion was created and the camaraderie behind the community.
- **FR-5.2 Terms & Conditions (`/terms`):** Covers fan-art submission rights, model reference usage rules, and commission disclaimers.

---

## 5. Non-Functional Requirements (NFR) & Motion Design

### NFR-1: First-Visit Intro Animation (ZZZ-Style Staggered Wipe)

- **Trigger:** Plays once per browser session (`sessionStorage` flag) upon first entering the Homepage (`/`), immediately handing off into the standard page reveal.
- **Visual Mechanics (AnimeJS + CSS `clip-path`):** Full-screen staggered 3-panel diagonal wipe transition where three vertical, slanted comic-book panels (`clip-path: polygon(...)`) containing character portraits slam into the viewport sequentially from alternating or parallel directions using a snappy spring/overshoot easing curve, separated by thick high-contrast borders and subtle inner image parallax.
- **Source art:** full-body transparent-PNG character model sheets (one per member; the Owner/lead portrait anchors the center panel). Panel borders echo the site's crimson-and-gold banner system.

### NFR-2: Global Page Transition Animation (Persona 5-Style Cut-In)

- **Trigger:** Executes on every route navigation across the web app.
- **6-Step Sequence (AnimeJS + SVG `<clipPath>`):**
  1. **Cut-In Reveal:** While remaining on the current route, wipe a jagged, torn-paper diagonal slit (`SVG <clipPath>`) open from left to right revealing a close-up character **eyes clip** (short muted autoplaying `<video>`, `playsinline`; **one of five is picked at random per navigation**) with subtle horizontal parallax drift. A static eye-frame image is the fallback where autoplay video is blocked.
  2. **Backdrop Expansion:** Expand a solid black backdrop vertically outward from a horizontal center line behind the cut-in overlay until the entire viewport is covered.
  3. **Route Swap:** Swap the underlying DOM/route to the destination page while the screen is fully masked.
  4. **Backdrop Collapse:** Collapse the solid black backdrop vertically back into the horizontal center line.
  5. **Cut-In Exit:** Wipe the jagged torn-paper character cut-in overlay closed from left to right.
  6. **Interactive Ready:** Unlock pointer events on the newly revealed page.

### NFR-2b: Brand Asset System & Delivery

Visual identity is supplied by the project's local brand inputs (kept out of version control). The frontend consumes them through these abstract asset classes; each public asset is optimized and uploaded to Object Storage (referenced by `avatarKey` / `cutInEyesKey` / `storageKey`), never committed to the repo.

- **Member model art:** full-body transparent PNGs + bust/avatar crops per member. Avatar crops drive the roster directory; full-body sheets drive profile hero sections and NFR-1 panels.
- **Cut-in eye clips:** a small set of short eye-close-up video clips for NFR-2 (random pick per navigation), each with a static fallback frame. NOTE: per `docs/FEEDBACK-REQUIREMENTS.md` NFR-1b/2b, this set (and the intro panel media) is now **owner-uploadable** (multiple images/videos per transition design, CRUD, stored in Object Storage) rather than a fixed built-in set; a built-in default remains as a fallback.
- **Section headers:** a matched family of ornamental banner plates (crimson + gold, distressed italic type) used as page/section titles across the public pages (e.g. "About Me", "Lore", "Stream Rules").
- **Mascot / reaction set:** a library of chibi animated emotes used tastefully for cursor/mascot, empty/loading/404 states, and hover reactions. All decorative motion respects `prefers-reduced-motion`.
- **Palette:** crimson (`#B01C1C`–`#D42E2E`), gold (`#E8B44A`), obsidian (`#121218`–`#1A1A22`), electric blue (`#2436E8`). Per-member accent is driven by `members.themeAccentHex`.
- **Delivery & performance:** raster art is served as sized `webp`/`avif` variants; animated emotes as `webp`/sprite rather than raw multi-MB GIFs. Preserve artist attribution (`artworks.artistName` / `artistSocialUrl`).

### NFR-3: Architecture, Resilience & Security

- **Layered Backend Architecture:** Enforce strict separation in C++ (`Presentation / Controllers` -> `Domain / UseCases & Entities` -> `Datasource / SQLite & S3 Adapters`).
- **Deployment Resilience:** Package the Drogon C++ binary and static frontend into multi-stage Docker images deployed on Kubernetes with liveness/readiness probes and persistent config maps/secrets.
- **Security:** Validate all uploaded fan-art MIME types and file sizes before generating Oracle Object Storage uploads; sanitize all user-submitted text inputs.

---

## 6. Data Model (SQLite tables)

> Stored in the single SQLite database file (`DATABASE_PATH`). Field names are the
> API/DTO camelCase contract; physical columns use snake_case (see
> `docs/ARCHITECTURE.md` §3 for the SQLite DDL). Array fields
> (`showcaseTiktokUrls`, `featuredTiktokUrls`) are persisted as JSON text (`TEXT`)
> and parsed in the Domain layer.

1. **`users`:** `{ userId (PK), email, passwordHash, googleSub, role ("OWNER"|"STAFF"), status ("PENDING"|"ACTIVE"|"SUSPENDED"), memberSlug, createdAt }`
2. **`members`:** `{ slug (PK), displayName, organizationRole ("OWNER"|"STAFF"), specialty ("VTUBER"|"VOICE_ACTOR"|"ARTIST"|"COOP"), tiktokUrl, bio, avatarKey, cutInEyesKey, themeAccentHex, displayOrder }`
3. **`commissions`:** `{ commissionId (PK), memberSlug, category ("VOICE_ACTING"|"ART"), isOpen, description, showcaseTiktokUrls[], updatedAt }`
4. **`artworks`:** `{ artworkId (PK), category ("MODEL_REF"|"FAN_ART"), title, artistName, artistSocialUrl, storageKey, status ("PENDING"|"APPROVED"|"REJECTED"), isFeatured, createdAt }`
5. **`site_settings`:** `{ settingId (PK = "GLOBAL"), liveStatus ("OFFLINE"|"LIVE"|"COOP_OPEN"), featuredTiktokUrls[], announcementBanner, updatedAt }`
