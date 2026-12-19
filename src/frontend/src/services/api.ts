/**
 * Typed REST client for the Drogon backend (`/api/*`).
 *
 * Response shapes match the C++ controllers in `src/backend/presentation/controllers/`:
 *   GET   /api/health
 *   GET   /api/roster                          GET /api/roster/{slug}
 *   PUT   /api/roster/me                       PUT /api/admin/roster/{slug}
 *   GET   /api/gallery                         POST /api/gallery/submit
 *   PATCH /api/admin/gallery/{artworkId}
 *   GET   /api/commissions                     PUT /api/commissions/{commissionId}
 *   GET   /api/settings                        PUT /api/settings
 *   POST  /api/auth/login/google               POST /api/auth/login (email)
 *   POST  /api/auth/register/personnel
 *   PATCH /api/admin/registrations/{userId}
 *
 * DTO field names follow SPEC.md SS6 (camelCase). Only generic role
 * identifiers are used (`Owner` / `Personnel` / `PublicViewer`).
 */

export type AccountRole = 'OWNER' | 'PERSONNEL';
export type AccountStatus = 'PENDING' | 'ACTIVE' | 'SUSPENDED';
export type OrganizationRole = 'OWNER' | 'PERSONNEL';
export type Specialty = 'VTUBER' | 'VOICE_ACTOR' | 'ARTIST' | 'COOP';
export type CommissionCategory = 'VOICE_ACTING' | 'ART';
export type ArtworkCategory = 'MODEL_REF' | 'FAN_ART';
export type ArtworkStatus = 'PENDING' | 'APPROVED' | 'REJECTED';
export type LiveStatus = 'OFFLINE' | 'LIVE' | 'COOP_OPEN';

export interface HealthStatus {
  status: string;
}

export interface MemberSummary {
  slug: string;
  displayName: string;
  specialty: Specialty;
  organizationRole: OrganizationRole;
  avatarUrl: string;
  themeAccentHex?: string;
}

export interface MemberProfile extends MemberSummary {
  bio: string;
  tiktokUrl: string;
  avatarUrl: string;
  cutInEyesUrl: string;
  themeAccentHex: string;
}

export interface Commission {
  commissionId: string;
  memberSlug: string;
  category: CommissionCategory;
  isOpen: boolean;
  description: string;
  showcaseTiktokUrls: string[];
}

export interface Artwork {
  artworkId: string;
  category: ArtworkCategory;
  title: string;
  artistName: string;
  artistSocialUrl: string;
  storageKey: string;
  isFeatured: boolean;
}

export interface SiteSettings {
  settingId: string;
  liveStatus: LiveStatus;
  featuredTiktokUrls: string[];
  announcementBanner?: string;
}

export interface GoogleLoginRequest {
  id_token: string;
}

export interface LoginEmailRequest {
  email: string;
  password: string;
}

export interface RegisterPersonnelRequest {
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
  imageData: string;
  mimeType: string;
}

export interface FanArtSubmitResponse {
  status: string;
  message: string;
}

export interface ModerationRequest {
  status: ArtworkStatus;
  isFeatured: boolean;
}

export interface ModerationResponse {
  status: string;
  artworkId: string;
}

export class ApiError extends Error {
  readonly status: number;
  readonly path: string;

  constructor(status: number, path: string, message?: string) {
    super(message ?? `API request failed: ${String(status)} ${path}`);
    this.name = 'ApiError';
    this.status = status;
    this.path = path;
  }
}

async function parseJson(response: Response): Promise<unknown> {
  const value: unknown = await response.json();
  return value;
}

async function extractApiErrorMessage(response: Response): Promise<string | undefined> {
  try {
    const data: unknown = await response.json();
    if (typeof data === 'object' && data !== null) {
      const record = data as Record<string, unknown>;
      const error = record.error;
      if (typeof error === 'string') {
        return error;
      }
    }
  } catch {
    // Non-JSON error body: fall through with no server message.
  }
  return undefined;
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
    const message = await extractApiErrorMessage(response);
    throw new ApiError(response.status, path, message);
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

export function getRoster(): Promise<MemberSummary[]> {
  return request<MemberSummary[]>('/api/roster');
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

export function submitFanArt(submission: SubmitFanArtRequest): Promise<FanArtSubmitResponse> {
  return request<FanArtSubmitResponse>('/api/gallery/submit', {
    method: 'POST',
    ...jsonBody(submission),
  });
}

export function moderateArtwork(
  artworkId: string,
  moderation: ModerationRequest,
): Promise<ModerationResponse> {
  return request<ModerationResponse>(`/api/admin/gallery/${encodeURIComponent(artworkId)}`, {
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

export function loginWithPassword(body: LoginEmailRequest): Promise<unknown> {
  return request<unknown>('/api/auth/login', {
    method: 'POST',
    ...jsonBody(body),
  });
}

export function registerPersonnel(body: RegisterPersonnelRequest): Promise<unknown> {
  return request<unknown>('/api/auth/register/personnel', {
    method: 'POST',
    ...jsonBody(body),
  });
}

export function approvePersonnelRegistration(
  userId: string,
  approval: ApprovalRequest,
): Promise<unknown> {
  return request<unknown>(`/api/admin/registrations/${encodeURIComponent(userId)}`, {
    method: 'PATCH',
    ...jsonBody(approval),
  });
}

/**
 * Real session check: `PUT /api/roster/me` requires an authenticated
 * (ACTIVE Personnel or Owner) session cookie. Without one the backend
 * rejects the request with 401, so a resolved promise means a session
 * exists.
 */
export async function checkSession(): Promise<boolean> {
  try {
    await updateOwnProfile({});
    return true;
  } catch {
    return false;
  }
}
