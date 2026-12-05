import { test, expect } from '@playwright/test';
import { readFileSync } from 'node:fs';

const source = readFileSync(
  new URL('../../../firmware-esp8266/include/web_ui.hpp', import.meta.url),
  'utf8',
);
const html = source.match(/R"HTML\(([\s\S]*)\)HTML";/)![1];

// Serve the exact embedded UI with a mocked HTTP device; no simulated physical LEDs.
test('NodeMCU UI applies settings, reports transport errors and stops with invalid inputs', async ({
  page,
}) => {
  let state = { count: 1, brightness: 5, period: 500, pattern: 'off' };
  let offline = false;
  await page.route('http://nodemcu.test/**', async (route) => {
    const request = route.request();
    const path = new URL(request.url()).pathname;
    if (path === '/')
      return route.fulfill({ contentType: 'text/html', body: html });
    if (offline) return route.abort();
    if (request.method() === 'POST') {
      expect(request.headers()['x-led-test']).toBe('1');
      if (path === '/api/stop') state.pattern = 'off';
      else {
        const values = new URLSearchParams(request.postData()!);
        state = {
          count: Number(values.get('count')),
          brightness: Number(values.get('brightness')),
          period: Number(values.get('period')),
          pattern: values.get('pattern')!,
        };
      }
    }
    return route.fulfill({ json: state });
  });
  await page.goto('http://nodemcu.test/');
  await expect(page.getByRole('status')).toHaveText('LEDs sind ausgeschaltet.');
  await page.getByLabel('Anzahl der LEDs').fill('75');
  await page.getByLabel('Leuchtmuster').selectOption('alternating');
  await page.getByLabel('Helligkeit in %').fill('8');
  await page.getByLabel('Schrittdauer in ms').fill('750');
  await page.getByRole('button', { name: 'Anwenden' }).click();
  await expect(page.getByRole('status')).toHaveText(
    'Muster aktiv · 75 LEDs · 8 %',
  );
  expect(state).toEqual({
    count: 75,
    brightness: 8,
    period: 750,
    pattern: 'alternating',
  });
  expect(
    await page.evaluate(
      () => document.documentElement.scrollWidth <= innerWidth,
    ),
  ).toBe(true);

  offline = true;
  await page.getByRole('button', { name: 'Alle LEDs aus' }).click();
  await expect(page.getByRole('status')).toContainText('LED-Zustand unbekannt');
  expect(state.pattern).toBe('alternating');
  offline = false;
  await page.getByLabel('Anzahl der LEDs').fill('0');
  await page.getByRole('button', { name: 'Alle LEDs aus' }).click();
  await expect(page.getByRole('status')).toHaveText('LEDs sind ausgeschaltet.');
  await expect(page.getByLabel('Anzahl der LEDs')).toHaveValue('75');
  expect(state.pattern).toBe('off');
});

test('NodeMCU stop follows an in-flight settings request', async ({ page }) => {
  let state = { count: 1, brightness: 5, period: 500, pattern: 'off' };
  let received = false;
  let release!: () => void;
  const gate = new Promise<void>((resolve) => (release = resolve));
  const writes: string[] = [];
  await page.route('http://nodemcu.test/**', async (route) => {
    const path = new URL(route.request().url()).pathname;
    if (path === '/')
      return route.fulfill({ contentType: 'text/html', body: html });
    if (path === '/api/settings') {
      received = true;
      await gate;
      state = { ...state, pattern: 'alternating' };
      writes.push('apply');
    }
    if (path === '/api/stop') {
      state.pattern = 'off';
      writes.push('stop');
    }
    return route.fulfill({ json: state });
  });
  await page.goto('http://nodemcu.test/');
  await expect(page.getByRole('status')).toHaveText('LEDs sind ausgeschaltet.');
  await page.getByLabel('Leuchtmuster').selectOption('alternating');
  await page.getByRole('button', { name: 'Anwenden' }).click();
  await expect.poll(() => received).toBe(true);
  await page.getByRole('button', { name: 'Alle LEDs aus' }).click();
  release();
  await expect.poll(() => writes).toEqual(['apply', 'stop']);
  await expect(page.getByRole('status')).toHaveText('LEDs sind ausgeschaltet.');
  await expect(page.getByLabel('Leuchtmuster')).toHaveValue('off');
});
