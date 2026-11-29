export let csrf = '';
export async function api(
  path: string,
  method = 'GET',
  body?: unknown,
): Promise<any> {
  const r = await fetch('/api/v1' + path, {
    method,
    headers: { 'Content-Type': 'application/json', 'X-CSRF-Token': csrf },
    body: body === undefined ? undefined : JSON.stringify(body),
  });
  const j = await r.json();
  if (!r.ok) throw new Error(j.error || `HTTP ${r.status}`);
  if (j.csrf) csrf = j.csrf;
  return j;
}
export const clone = <T>(value: T): T => JSON.parse(JSON.stringify(value));
export function rgb(pixel: number[] | undefined) {
  return pixel ? `rgb(${pixel.join(',')})` : 'rgb(0,0,0)';
}

export function parseInstant(text: string): number {
  if (!/(Z|[+-]\d{2}:\d{2})$/.test(text) || !Number.isFinite(Date.parse(text)))
    throw new Error('UTC-Instant mit Z oder eindeutigem Offset erforderlich.');
  return Date.parse(text) / 1000;
}
