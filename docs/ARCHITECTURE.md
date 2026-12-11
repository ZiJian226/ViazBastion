# ViazBastion — System & Software Architecture

> **Reference:** Built to satisfy `docs/SPEC.md` (`FR-1` through `FR-5`, `NFR-1` through `NFR-3`). All architectural identifiers strictly use generic roles (`Owner`, `Staff`, `PublicViewer`).

---

## 1. High-Level System & Deployment Topology

ViazBastion runs as a decoupled two-tier web application deployed on an **Oracle Cloud Always Free VM** using **Docker + Kubernetes (K3s)** behind a **Caddy** reverse proxy (`viazbastion.ddns.net`).

```mermaid
flowchart LR
    Client["Client Browser\n(PublicViewer / Staff / Owner)"] -->|HTTPS / No-IP DDNS| Caddy["Caddy Ingress / Reverse Proxy\n(Auto TLS)"]

    subgraph K8s["Oracle Cloud Always Free VM (Kubernetes Cluster)"]
        Caddy -->|Static Assets /*| Frontend["Frontend Pod\n(Vite + TypeScript + Tailwind + AnimeJS)"]
        Caddy -->|/api/*| Backend["Backend Pod\n(C++20 Drogon REST API)"]
    end

    Backend <-->|HTTPS / OCI SDK| NoSQL[("Oracle Cloud NoSQL\n(Always Free Tables)")]
    Backend <-->|S3 API / Presigned URLs| ObjStore[("Oracle Object Storage\n(ap-singapore-1 S3 Bucket)")]
    Backend -->|STARTTLS :587| SMTP["OCI Email Delivery\n(SMTP)"]
    Client -->|Direct CDN Asset Fetch| ObjStore
    Client <-->|OAuth 2.0 Token| Google["Google OAuth 2.0"]
```

## 2. C++20 Drogon Layered Backend Architecture

The C++20 backend under `src/backend/` enforces strict **Presentation -> Domain -> Datasource** dependency inversion:
- **Presentation** (`controllers/`, `filters/`): Drogon `HttpController` endpoints and JWT/RBAC middleware filters (`OwnerOnlyFilter`, `AuthenticatedStaffFilter`). Translates HTTP JSON requests into Domain DTOs.
- **Domain** (`domain/entities/`, `domain/usecases/`, `domain/ports/`): Pure C++20 business logic, entities, and abstract repository/gateway interfaces (`*Repository`, `*Gateway`). Zero dependency on Drogon HTTP or OCI SDK headers.
- **Datasource** (`datasource/nosql/`, `datasource/s3/`, `datasource/auth/`): Concrete implementations connecting to Oracle Cloud NoSQL, Oracle Object Storage (S3-compatible), Google OAuth token verification, and OCI SMTP.

```mermaid
classDiagram
    direction TB

    namespace Presentation {
        class AuthController {
            +loginWithGoogle(req, callback)
            +registerStaff(req, callback)
            +approveStaffAccount(req, callback)
        }
        class RosterController {
            +getPublicRoster(req, callback)
            +getMemberProfile(req, callback)
            +updateOwnProfile(req, callback)
            +ownerManageProfile(req, callback)
        }
        class GalleryController {
            +listApprovedArtworks(req, callback)
            +submitPublicFanArt(req, callback)
            +moderateArtwork(req, callback)
        }
        class CommissionController {
            +listCommissions(req, callback)
            +updateCommissionSlot(req, callback)
        }
        class SiteSettingsController {
            +getGlobalSettings(req, callback)
            +updateGlobalSettings(req, callback)
        }
    }

    namespace Domain {
        class UserAccount {
            +userId: string
            +email: string
            +role: AccountRole
            +status: AccountStatus
            +memberSlug: string
        }
        class MemberProfile {
            +slug: string
            +displayName: string
            +organizationRole: OrgRole
            +specialty: Specialty
            +accentColorHex: string
        }
        class ApproveStaffRegistrationUseCase {
            -userRepo: IUserRepository
            -mailGateway: IEmailGateway
            +execute(ownerId, targetUserId, decision)
        }
        class SubmitFanArtUseCase {
            -artworkRepo: IArtworkRepository
            -storageGateway: IObjectStorageGateway
            +execute(submissionDTO, imageBytes)
        }
        class ModerateArtworkUseCase {
            -artworkRepo: IArtworkRepository
            +execute(ownerId, artworkId, status, isFeatured)
        }
        class IUserRepository {
            <<interface>>
            +findById(userId)
            +findByEmail(email)
            +save(userAccount)
        }
        class IArtworkRepository {
            <<interface>>
            +findByStatus(status)
            +insert(artwork)
            +updateModeration(artworkId, status, isFeatured)
        }
        class IObjectStorageGateway {
            <<interface>>
            +putObject(key, bytes, mimeType)
            +deleteObject(key)
            +buildPublicUrl(key)
        }
        class IEmailGateway {
            <<interface>>
            +sendAccountStatusEmail(toEmail, status)
        }
    }

    namespace Datasource {
        class OracleNoSqlUserRepository {
            -nosqlClient: OciNoSqlClient
            +findById(userId)
            +findByEmail(email)
            +save(userAccount)
        }
        class OracleNoSqlArtworkRepository {
            -nosqlClient: OciNoSqlClient
            +findByStatus(status)
            +insert(artwork)
            +updateModeration(artworkId, status, isFeatured)
        }
        class OracleS3StorageAdapter {
            -s3Endpoint: string
            -bucketName: string
            +putObject(key, bytes, mimeType)
            +deleteObject(key)
            +buildPublicUrl(key)
        }
        class OciSmtpEmailAdapter {
            -smtpHost: string
            +sendAccountStatusEmail(toEmail, status)
        }
    }

    AuthController --> ApproveStaffRegistrationUseCase
    GalleryController --> SubmitFanArtUseCase
    GalleryController --> ModerateArtworkUseCase

    ApproveStaffRegistrationUseCase --> IUserRepository
    ApproveStaffRegistrationUseCase --> IEmailGateway
    SubmitFanArtUseCase --> IArtworkRepository
    SubmitFanArtUseCase --> IObjectStorageGateway
    ModerateArtworkUseCase --> IArtworkRepository

    OracleNoSqlUserRepository ..|> IUserRepository
    OracleNoSqlArtworkRepository ..|> IArtworkRepository
    OracleS3StorageAdapter ..|> IObjectStorageGateway
    OciSmtpEmailAdapter ..|> IEmailGateway
```


## 3. Oracle Cloud NoSQL Database DDL

Oracle Cloud NoSQL uses strongly-typed SQL-like DDL with JSON fields for flexible nested arrays (`showcase_tiktok_urls`, `featured_tiktok_urls`).
```sql
-- 1. Users Table (Owner seeded by default; Staff require Owner approval)
CREATE TABLE IF NOT EXISTS users (
    user_id STRING,
    email STRING,
    password_hash STRING,
    google_sub STRING,
    role STRING,          -- 'OWNER' | 'STAFF'
    status STRING,        -- 'PENDING' | 'ACTIVE' | 'SUSPENDED'
    member_slug STRING,
    created_at TIMESTAMP(3),
    PRIMARY KEY (SHARD(user_id))
);
CREATE INDEX IF NOT EXISTS idx_users_email ON users (email);
CREATE INDEX IF NOT EXISTS idx_users_status ON users (status);

-- 2. Members Table (Owner & Staff Public Profiles)
CREATE TABLE IF NOT EXISTS members (
    slug STRING,
    display_name STRING,
    organization_role STRING, -- 'OWNER' | 'STAFF'
    specialty STRING,         -- 'VTUBER' | 'VOICE_ACTOR' | 'ARTIST' | 'COOP'
    tiktok_url STRING,
    bio STRING,
    avatar_key STRING,
    cut_in_eyes_key STRING,
    theme_accent_hex STRING,
    display_order INTEGER,
    PRIMARY KEY (SHARD(slug))
);

-- 3. Commissions Table (Voice Acting & Art Showcases)
CREATE TABLE IF NOT EXISTS commissions (
    commission_id STRING,
    member_slug STRING,
    category STRING,          -- 'VOICE_ACTING' | 'ART'
    is_open BOOLEAN,
    description STRING,
    showcase_tiktok_urls JSON,
    updated_at TIMESTAMP(3),
    PRIMARY KEY (SHARD(member_slug), commission_id)
);

-- 4. Artworks Table (Model References & Public Fan-Art Submissions)
CREATE TABLE IF NOT EXISTS artworks (
    artwork_id STRING,
    category STRING,          -- 'MODEL_REF' | 'FAN_ART'
    title STRING,
    artist_name STRING,
    artist_social_url STRING,
    storage_key STRING,
    status STRING,            -- 'PENDING' | 'APPROVED' | 'REJECTED'
    is_featured BOOLEAN,
    created_at TIMESTAMP(3),
    PRIMARY KEY (SHARD(status), artwork_id)
);

-- 5. Site Settings Table (Singleton Global Config)
CREATE TABLE IF NOT EXISTS site_settings (
    setting_id STRING,        -- Fixed key: 'GLOBAL'
    live_status STRING,       -- 'OFFLINE' | 'LIVE' | 'COOP_OPEN'
    featured_tiktok_urls JSON,
    announcement_banner STRING,
    updated_at TIMESTAMP(3),
    PRIMARY KEY (SHARD(setting_id))
);
```
## 4. Core Sequence Flows
### 4.1 Staff Registration & Owner Approval (FR-1.2, FR-1.3, FR-2.1)
```mermaid
sequenceDiagram
    actor Applicant as Prospective Staff
    actor Owner as Owner
    participant UI as Frontend SPA
    participant API as AuthController (C++)
    participant DB as Oracle NoSQL
    participant Mail as OCI SMTP

    Applicant->>UI: Click "Register as Staff" (Google OAuth / Email)
    UI->>API: POST /api/auth/register
    API->>DB: INSERT users (role='STAFF', status='PENDING')
    DB-->>API: Saved Pending User
    API-->>UI: 202 Accepted ("Awaiting Owner Approval")

    Owner->>UI: Open Owner Dashboard -> Registry Tab
    UI->>API: GET /api/admin/registrations (Owner JWT)
    API->>DB: SELECT * FROM users WHERE status='PENDING'
    DB-->>API: Pending List
    API-->>UI: Render Pending Applicants

    Owner->>UI: Click "Approve"
    UI->>API: PATCH /api/admin/registrations/{userId} (status='ACTIVE')
    API->>DB: UPDATE users SET status='ACTIVE'
    API->>Mail: Send approval notification email
    API-->>UI: 200 OK
```
### 4.3 Frontend Motion & Transition Lifecycle (NFR-1 & NFR-2)
```mermaid
sequenceDiagram
    actor Visitor as PublicViewer
    participant Router as SPA Router
    participant ZZZ as IntroPanelOverlay (NFR-1)
    participant P5 as CutInTransitionOverlay (NFR-2)
    participant Page as Target View

    Visitor->>Router: First visit to "/"
    Router->>ZZZ: Check sessionStorage("vb_intro_seen") == null
    ZZZ->>ZZZ: AnimeJS 3-panel slanted polygon wipe + parallax
    ZZZ->>Router: Set sessionStorage("vb_intro_seen") = "1"
    Router->>Page: Reveal Homepage

    Visitor->>Router: Click navigation link (e.g., "/commissions")
    Router->>P5: Trigger 6-step Persona 5 cut-in transition
    P5->>P5: Step 1: Wipe SVG jagged eyes slit open (L -> R)
    P5->>P5: Step 2: Expand black backdrop from center line
    P5->>Router: Step 3: Swap DOM route to "/commissions"
    P5->>P5: Step 4: Collapse black backdrop to center line
    P5->>P5: Step 5: Wipe SVG jagged eyes slit closed (L -> R)
    P5->>Page: Step 6: Unlock pointer events on new page
```
## 5. Recommended Directory Layout
```ascii
ViazBastion/
├── .ai/                          # Gitignored local lore & cross-agent state
│   ├── handover/
│   │   └── STATE.md              # Continuous handover file (Kilo Code / Cline / OpenCode)
│   └── lore/
│       ├── aaronviaz.md          # Exported character lore
│       └── art-ref/              # Exported character model PNGs
├── docs/
│   ├── SPEC.md                   # Functional & Non-Functional Requirements
│   └── ARCHITECTURE.md           # This file (Topology, C++ UML, NoSQL DDL, Sequences)
├── deploy/
│   ├── docker/
│   │   ├── backend.Dockerfile    # Multi-stage C++20 Drogon build
│   │   └── frontend.Dockerfile   # Vite build + Caddy static server
│   └── k8s/
│       ├── namespace.yaml
│       ├── configmap.yaml
│       ├── secrets.example.yaml
│       ├── backend-deployment.yaml
│       ├── frontend-deployment.yaml
│       └── caddy-ingress.yaml
├── src/
│   ├── backend/                  # C++20 Drogon Application
│   │   ├── CMakeLists.txt
│   │   ├── config.json
│   │   ├── main.cc
│   │   ├── presentation/         # Controllers & JWT/RBAC Filters
│   │   ├── domain/               # Pure C++20 Entities, UseCases & Interfaces
│   │   └── datasource/           # Oracle NoSQL, S3 Storage & OCI SMTP Adapters
│   └── frontend/                 # Vite + TypeScript + Tailwind CSS + AnimeJS
│       ├── package.json
│       ├── index.html
│       └── src/
│           ├── animations/       # ZZZ 3-panel intro & Persona 5 SVG cut-in controllers
│           ├── components/       # Topbar, Bottombar, Audio/Video showcases
│           ├── pages/            # Home, Staff, Gallery, Commissions, About, Terms, Dashboards
│           └── services/         # Typed REST API client
├── .env.example
├── .gitignore
├── AGENTS.md
└── README.md
```