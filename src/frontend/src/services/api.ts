/**
 * Typed REST client for the Drogon backend (`/api/*`).
 *
 * Routes match the scaffolded C++ controllers in `src/backend/presentation/controllers/`:
 *   GET   /api/health
 *   GET   /api/roster                          GET /api/roster/{slug}
 *   PUT   /api/roster/me                       PUT /api/admin/roster/{slug}
 *   GET   /api/gallery                         POST /api/gallery/submit
 *   PATCH /api/admin/gallery/{artworkId}
 *   GET   /api/commissions                     PUT /api/commissions/{commissionId}
 *   GET   /api/settings                        PUT /api/settings
 *   POST  /api/auth/login/google               POST /api/auth/register/staff
 *   PATCH /api/admin/registrations/{userId}
 *
 * DTO field names follow SPEC.md SS6 (camelCase). Only generic role
 * identifiers are used (`Owner` / `Staff` / `PublicViewer`).
 */

export type AccountRole = 'OWNER' | 'STAFF';
export type AccountStatus = 'PENDING' | 'ACTIVE' | 'SUSPENDED';
export type OrganizationRole = 'OWNER' | 'STAFF';
export type Specialty = 'VTUBER' | 'VOICE_ACTOR' | 'ARTIST' | 'COOP';
export type CommissionCategory = 'VOICE_ACTING' | 'ART';
export type ArtworkCategory = 'MODEL_REF' | 'FAN_ART';
export type ArtworkStatus = 'PENDING' | 'APPROVED' | 'REJECTED';
export type LiveStatus = 'OFFLINE' | 'LIVE' | 'COOP_OPEN';

export interface HealthStatus {
  status: string;
}

export interface MemberProfile {
  slug: string;
  displayName: string;
  organizationRole: OrganizationRole;
  specialty: Specialty;
  tiktokUrl: string;
  bio: string;
  avatarKey: string;
  cutInEyesKey: string;
  themeAccentHex: string;
  displayOrder: number;
}

export interface Commission {
  commissionId: string;
  memberSlug: string;
  category: CommissionCategory;
  isOpen: boolean;
  description: string;
  showcaseTiktokUrls: string[];
  updatedAt: string;
}

export interface Artwork {
  artworkId: string;
  category: ArtworkCategory;
  title: string;
  artistName: string;
  artistSocialUrl: string;
  storageKey: string;
  status: ArtworkStatus;
  isFeatured: boolean;
  createdAt: string;
}

export interface SiteSettings {
  settingId: string;
  liveStatus: LiveStatus;
  featuredTiktokUrls: string[];
  announcementBanner: string;
  updatedAt: string;
}

export interface GoogleLoginRequest {
  idToken: string;
}

export interface RegisterStaffRequest {
  email: string;
  password: string;
  displayName?: string;
}

export interface ApprovalRequest {
  status: AccountStatus;
}

export interface SubmitFanArtRequest {
  title: string;
  artistName: string;
  artistSocialUrl: string;
  category: ArtworkCategory;
}

/** TODO(backend): confirm moderation payload field names with GalleryController. */
export interface ModerationRequest {
  status: ArtworkStatus;
  isFeatured: boolean;
}

export class ApiError extends Error {
  readonly status: number;
  readonly path: string;

  constructor(status: number, path: string) {
    super(`API request failed: ${String(status)} ${path}`);
    this.name = 'ApiError';
    this.status = status;
    this.path = path;
  }
}

async function parseJson(response: Response): Promise<unknown> {
  const value: unknown = await response.json();
  return value;
}

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  const headers = new Headers(init?.headers);
  if (init?.body !== undefined && !headers.has('Content-Type')) {
    headers.set('Content-Type', 'application/json');
  }
  const response = await fetch(path, {
    ...init,
    credentials: 'include',
    headers,
  });
  if (!response.ok) {
    throw new ApiError(response.status, path);
  }
  const data = await parseJson(response);
  return data as T;
}

function jsonBody(body: unknown): RequestInit {
  return { body: JSON.stringify(body) };
}

export function getHealth(): Promise<HealthStatus> {
  return request<HealthStatus>('/api/health');
}

export function getRoster(): Promise<MemberProfile[]> {
  return request<MemberProfile[]>('/api/roster');
}

export function getMember(slug: string): Promise<MemberProfile> {
  return request<MemberProfile>(`/api/roster/${encodeURIComponent(slug)}`);
}

export function updateOwnProfile(profile: Partial<MemberProfile>): Promise<MemberProfile> {
  return request<MemberProfile>('/api/roster/me', {
    method: 'PUT',
    ...jsonBody(profile),
  });
}

export function ownerUpdateMember(
  slug: string,
  profile: Partial<MemberProfile>,
): Promise<MemberProfile> {
  return request<MemberProfile>(`/api/admin/roster/${encodeURIComponent(slug)}`, {
    method: 'PUT',
    ...jsonBody(profile),
  });
}

export function listGallery(): Promise<Artwork[]> {
  return request<Artwork[]>('/api/gallery');
}

/**
 * Fan-art submission. The backend validates the uploaded file's magic
 * bytes and size before issuing any presigned URL; this JSON stub is
 * replaced by the file upload flow (see Gallery page TODO).
 */
export function submitFanArt(submission: SubmitFanArtRequest): Promise<Artwork> {
  return request<Artwork>('/api/gallery/submit', {
    method: 'POST',
    ...jsonBody(submission),
  });
}

export function moderateArtwork(
  artworkId: string,
  moderation: ModerationRequest,
): Promise<Artwork> {
  return request<Artwork>(`/api/admin/gallery/${encodeURIComponent(artworkId)}`, {
    method: 'PATCH',
    ...jsonBody(moderation),
  });
}

export function listCommissions(): Promise<Commission[]> {
  return request<Commission[]>('/api/commissions');
}

export function updateCommissionSlot(
  commissionId: string,
  commission: Partial<Commission>,
): Promise<Commission> {
  return request<Commission>(`/api/commissions/${encodeURIComponent(commissionId)}`, {
    method: 'PUT',
    ...jsonBody(commission),
  });
}

export function getSettings(): Promise<SiteSettings> {
  return request<SiteSettings>('/api/settings');
}

export function updateSettings(settings: Partial<SiteSettings>): Promise<SiteSettings> {
  return request<SiteSettings>('/api/settings', {
    method: 'PUT',
    ...jsonBody(settings),
  });
}

export function loginWithGoogle(body: GoogleLoginRequest): Promise<unknown> {
  return request<unknown>('/api/auth/login/google', {
    method: 'POST',
    ...jsonBody(body),
  });
}

export function registerStaff(body: RegisterStaffRequest): Promise<unknown> {
  return request<unknown>('/api/auth/register/staff', {
    method: 'POST',
    ...jsonBody(body),
  });
}

export function approveStaffRegistration(
  userId: string,
  approval: ApprovalRequest,
): Promise<unknown> {
  return request<unknown>(`/api/admin/registrations/${encodeURIComponent(userId)}`, {
    method: 'PATCH',
    ...jsonBody(approval),
  });
}
