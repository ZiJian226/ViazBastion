/**
 * TikTok URLs from CMS/API/user input are untrusted.
 * Parse with the URL parser, then require a full-string match against the
 * allowlist from AGENTS.md. Every other scheme, host, port and userinfo
 * is rejected.
 */
// eslint-disable-next-line security/detect-unsafe-regex -- AGENTS.md mandates this exact anchored pattern; its nested optional groups are disjoint (digits vs slash vs query), and inputs are length-bounded below.
const TIKTOK_URL_PATTERN = /^https:\/\/(?:www\.)?tiktok\.com\/@[A-Za-z0-9._-]+(?:\/video\/[0-9]+)?\/?(?:\?[A-Za-z0-9._~%&=+-]*)?$/;

export function isValidTiktokUrl(value: string): boolean {
  if (value.length > 2048) {
    return false;
  }
  let parsed: URL;
  try {
    parsed = new URL(value);
  } catch {
    return false;
  }
  if (parsed.username !== '' || parsed.password !== '' || parsed.port !== '') {
    return false;
  }
  if (parsed.protocol !== 'https:') {
    return false;
  }
  return TIKTOK_URL_PATTERN.test(value);
}

export function validTiktokUrls(values: readonly string[]): string[] {
  return values.filter((value) => isValidTiktokUrl(value));
}
