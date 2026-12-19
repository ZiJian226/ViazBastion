# ViazBastion — Feedback Requirements Addendum (post-live review)

> Source: owner + Aaron's review of https://viazbastion.ddns.net/. This extends
> `docs/SPEC.md`. New functional requirements are numbered **FR-6+**; motion
> changes extend **NFR-1/NFR-2**. Generic role identifiers only in code/schema
> (now `Owner` / `Personnel` / `PublicViewer`). Real names/handles stay in
> seed/CMS data, never in source logic.

---

## FR-0 (cross-cutting): Persist everything in DB + Object Storage

Every setting, profile field, uploaded photo/video, site/theme/transition config
and CMS content is stored in SQLite (structured data) and Oracle Object Storage
(media binaries, referenced by key). No state in the image, in localStorage-only,
or hard-coded. This applies to all FRs below.

## FR-6: Terminology rename — "Staff" → "Personnel"

Global rename across frontend, backend, database, API routes/DTOs, and all `.md`
docs. The generic role is now **`Personnel`** (was `Staff`). Keep migration-safe:
existing `STAFF` enum values in data may map to `PERSONNEL`, or keep the stored
enum and only rename the user-facing term + type names — decide once and apply
consistently (prefer renaming the type/term; a data migration for the enum string
is optional and must be reversible).

## FR-7: Reusable embedded media carousel (used everywhere)

One component reused across Highlights, personnel galleries, and commission
showcases.

- **Image item:** static.
- **Video item:** muted autoplay **on hover**.
- Lazy-loads items until the fetched source is exhausted.
- Embeds TikTok / Twitch / YouTube. Reference implementations:
  `ContentHighlightsSection.tsx` and `VideoEmbedWithAudio.tsx` in
  github.com/ZiJian226/SiTrAiRsMY (patterns only — reimplement in this stack).

## FR-8: Homepage sections (ordered)

1. **Welcome / Viaz Bastion** hero (DONE).
2. **Live stream player** — one large embedded player from Aaron's TikTok OR
   Twitch, whichever is currently live. If both offline, show an "offline" state.
   (Twitch: `twitch.tv/aaronviazvt`; TikTok: `tiktok.com/@aaronviaz`.)
3. **Highlights** (renamed from "Featured videos") — embedded carousel grid
   (FR-7), videos fetched dynamically from `tiktok.com/@aaronviaz`, ordered by
   top/latest, lazy-loaded to end of available videos.

## FR-9: Personnel directory + profile pages

- **Directory:** grid where each card shows the personnel's profile-picture
  thumbnail, name, role, sub-talent.
- **Profile page** (design reference: StarMy talent profiles): background portrait
  image, profile picture, Name, Role, Bio, **Social links** (edit mode:
  dynamically add/remove links + editable display text per link), **Video gallery**
  (single-row, fetched from their TikTok, lazy-loaded), **Photo carousel**
  (personnel-managed CRUD uploads to Object Storage).

## FR-10: Gallery page sections

1. Official VTuber **model reference**.
2. **Fan-art**.
3. **Submit fan-art** (public upload, existing moderation gate).

## FR-11: Commissions page sections

Grouped by category, each with a personnel subsection and showcase + request flow:

- **Voice acting** → per-personnel → showcases (embedded image/video, FR-7) +
  submit commission request.
- **Illustration & art** → per-personnel → showcases + submit commission request.

## FR-12: Auth & account flows

- **Post-login redirect:** to the user's dedicated dashboard (Owner dashboard or
  Personnel dashboard) by role.
- **Logout** (currently missing).
- **Account settings:** reset password, change email, MFA/multi-factor.
- **Google login (fix):** must open a Google popup, user authorizes, app receives
  the Google auth token dynamically and authenticates; then branch on
  existing-vs-new account. The current inline flow is wrong.
- Personnel may customize only: their own profile; gallery items (if sub-role is
  voice actor / artist / cosplayer); commissions (if sub-role is voice actor /
  artist).

## FR-13: Personnel dashboard (dedicated pages, not reused public pages)

Each customization view is its own `.ts` page (an `{id}`-parameterized edit
framework like StarMy's is acceptable):

- Edit own profile.
- Manage own gallery items (sub-role gated).
- Manage own commissions: a dedicated page to CRUD what shows in their embedded
  showcase carousel (sub-role gated).

## FR-14: Owner dashboard (dedicated nested pages)

Each nav item routes to its own `.ts` page (none should reuse a public page):

1. **Account registrations:** page listing all registration requests with full
   details. Sensitive fields are masked in the UI: the password is never shown
   (it is only stored hashed), and the email is displayed masked — first 5
   characters of the local part, then `@` and the domain (e.g. `aaron@gmail.com`
   -> `aaron@gmail.com` only if local part <=5 else `aaro…@gmail.com`; render the
   first 5 chars then the `@domain`). Owner approves/rejects each request.
2. **Edit profiles:** an intermediate selector page (a CRUD table of profiles) to
   pick whose profile to edit, then the dedicated edit page. Personnel can only
   view/edit their own.
3. **Fan-art moderation:** page to CRUD / approve / reject / reorder fan-art for
   the Gallery page.
4. **Site settings:** page with sections (each with subsections): transition
   customization, site color customization, homepage customization, gallery-page
   customization, About & Terms customization, etc.

## NFR-1b / NFR-2b: Transition customization (addresses the review)

The current ZZZ intro and Persona cut-in are not the intended look (cut-in edge
reads "doodle", not sharp). Instead of one hard-coded design:

- Provide **several selectable transition designs** for both the intro and the
  route cut-in.
- Each design exposes **tunable fields** (e.g. edge shape/sharpness, timing,
  colors, panel count).
- **Owner-uploaded media (multiple):** the owner can upload a **set of images
  and/or videos** that a transition design uses — e.g. the intro panel portraits
  and the route cut-in clips. Supports **multiple items per design** (CRUD: add /
  remove / reorder), and the transition picks from the set (the NFR-2 "random 1
  of N" cut-in clips become this owner-managed set, no longer a fixed 5). Image
  item = static; video item = muted autoplay (consistent with FR-7). Uploads go
  to **Object Storage** (referenced by key) with backend MIME/size validation;
  the chosen design + its media keys + tuned fields all persist (FR-0). Keep a
  built-in default set so a transition still renders before any upload.
- Managed from the Owner **site settings → transition customization** page
  (FR-14.4) and persisted (FR-0).

---

## Seed data corrections (apply in `.ai/seed/fixtures.sqlite.json`)

Personnel handles (replace the placeholder TikTok URLs):
| slug | name | talent / sub-role | handles |
| :-- | :-- | :-- | :-- |
| aaron-viaz | Aaron Viaz | Owner / VTuber | tiktok @aaronviaz, twitch aaronviazvt |
| selith-draven | Selith Draven | voice actor | tiktok @selith.dravenva |
| jasline | Jasline | voice actor (+ cosplayer) | VA @motherjasline, cosplay @jasline_my |
| red-red | Red-Red | artist | tiktok @redred_8838 |
| mun | Mun | gamer (boy) | tiktok @mun_0004 |
| auretta | Auretta | gamer (girl) | tiktok @luxretta2311 |
| lyne-viaz | LyneViaz | cosplayer | tiktok @nonchalantlyne |

Notes:

- A personnel may have **multiple social links / platforms** (e.g. Jasline's two
  TikTok accounts; Aaron's TikTok + Twitch) — the social-links model must be a
  list, not a single `tiktokUrl` (ties to FR-9 editable links).
- "gamer" = ordinary gamer, not a streamer (no live/commission showcase expected).
- Three new personnel (mun, auretta, lyne-viaz) are added to the roster.
