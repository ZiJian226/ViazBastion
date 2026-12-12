export const MAX_FAN_ART_BYTES = 5 * 1024 * 1024;

export function detectImageMimeType(bytes: Uint8Array): string | null {
  if (bytes.length < 3) {
    return null;
  }
  if (bytes[0] === 0xff && bytes[1] === 0xd8 && bytes[2] === 0xff) {
    return 'image/jpeg';
  }
  if (
    bytes[0] === 0x89 && bytes[1] === 0x50 && bytes[2] === 0x4e && bytes[3] === 0x47
  ) {
    return 'image/png';
  }
  if (
    bytes[0] === 0x47 && bytes[1] === 0x49 && bytes[2] === 0x46 &&
    (bytes[3] === 0x38 || bytes[3] === 0x37) &&
    (bytes[4] === 0x39 || bytes[4] === 0x37)
  ) {
    return 'image/gif';
  }
  if (
    bytes[0] === 0x52 && bytes[1] === 0x49 && bytes[2] === 0x46 && bytes[3] === 0x46 &&
    bytes.length >= 12
  ) {
    const webp = String.fromCharCode(bytes[8], bytes[9], bytes[10], bytes[11]);
    if (webp === 'WEBP') {
      return 'image/webp';
    }
  }
  return null;
}

function bytesToBase64(bytes: Uint8Array): string {
  let binary = '';
  const chunkSize = 0x8000;
  for (let i = 0; i < bytes.length; i += chunkSize) {
    const chunk = bytes.subarray(i, i + chunkSize);
    binary += String.fromCharCode(...chunk);
  }
  return btoa(binary);
}

export interface FanArtFileContent {
  imageData: string;
  mimeType: string;
}

/**
 * Client-side fan-art gate (backend re-validates magic bytes and size):
 * enforce the explicit max size and the supported image magic bytes.
 */
export async function readFanArtFile(file: File): Promise<FanArtFileContent> {
  if (file.size > MAX_FAN_ART_BYTES) {
    throw new Error('File exceeds the maximum size of 5 MB.');
  }
  const buffer = new Uint8Array(await file.arrayBuffer());
  const mimeType = detectImageMimeType(buffer);
  if (mimeType === null) {
    throw new Error('Unsupported image type. Use JPEG, PNG, WebP, or GIF.');
  }
  return { imageData: bytesToBase64(buffer), mimeType };
}
