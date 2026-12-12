interface TiktokOembedData {
  html?: unknown;
}

/**
 * Fetch the keyless TikTok oEmbed for a video/profile URL.
 * Returns the embed HTML, or null when the endpoint is unavailable.
 */
export async function fetchTiktokOembed(url: string): Promise<string | null> {
  const endpoint = `https://www.tiktok.com/oembed?url=${encodeURIComponent(url)}`;
  const response = await fetch(endpoint);
  if (!response.ok) {
    return null;
  }
  const data: unknown = await response.json();
  if (typeof data !== 'object' || data === null) {
    return null;
  }
  const html = (data as TiktokOembedData).html;
  if (typeof html === 'string') {
    return html;
  }
  return null;
}
