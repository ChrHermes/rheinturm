import { test, expect } from '@playwright/test';

test('dim commanded pixels remain readable, black stays dark and preview is isolated', async ({
  page,
}) => {
  await page.goto('/');
  await page.getByLabel('Admin-Passwort').fill('Ephemeral-test-only-123');
  await page.getByRole('button', { name: 'Anmelden', exact: true }).click();
  await expect(page.getByRole('heading', { name: 'Dashboard' })).toBeVisible();
  const { csrf } = await (
    await page.request.get('/api/v1/auth/session')
  ).json();
  const config = await (await page.request.get('/api/v1/config')).json();
  const original = structuredClone(config);
  config.mode = 'day';
  config.timezone = 'UTC';
  config.hardware.confirmed = false;
  Object.assign(config.profiles.day, {
    effect: 'solid',
    brightness: 1,
    separatorBrightness: 100,
    color: '#0000FF',
    separatorColor: '#FF0000',
    off: false,
  });
  const applied = await page.request.put('/api/v1/config', {
    headers: { 'X-CSRF-Token': csrf },
    data: config,
  });
  expect(applied.ok()).toBe(true);
  const before = await applied.json();
  await page.reload();
  await expect(page.getByRole('heading', { name: 'Dashboard' })).toBeVisible();
  const response = page.waitForResponse((r) =>
    r.url().endsWith('/api/v1/preview'),
  );
  await page.getByRole('button', { name: '12:34:56', exact: true }).click();
  const preview = await (await response).json();
  expect(
    preview.pixels.filter((p: number[]) => p.some((v) => v > 0)),
  ).toHaveLength(36);
  expect(Math.max(...preview.pixels[1])).toBeLessThan(5);
  await expect(page.locator('[data-light="on"]')).toHaveCount(36);
  for (const theme of ['light', 'dark']) {
    await page.getByLabel('Darstellung').selectOption(theme);
    const lens = page.locator('[data-position="hours_tens_0"]');
    const emitted = await lens.locator('circle[filter]').getAttribute('fill');
    const channels = emitted!.match(/\d+/g)!.map(Number);
    expect(channels[0]).toBe(0);
    expect(channels[1]).toBe(0);
    expect(channels[2]).toBeGreaterThan(190);
    const core = await lens
      .locator('[data-light="on"] circle')
      .last()
      .getAttribute('fill');
    expect(
      core!
        .match(/\d+/g)!
        .map(Number)
        .every((v) => v >= 210),
    ).toBe(true);
    await expect(page.locator('[data-light="off"] [filter]')).toHaveCount(0);
    await expect(page.locator('[data-light="off"] circle')).toHaveCount(0);
    const ring = page.locator('[data-position="ring_upper"]');
    await expect(ring.locator('rect[filter]')).toHaveCount(7);
    expect(
      (await ring.locator('rect[filter]').first().getAttribute('fill'))!
        .match(/\d+/g)!
        .map(Number),
    ).toEqual([expect.any(Number), 0, 0]);
  }
  expect(await (await page.request.get('/api/v1/config')).json()).toEqual(
    before,
  );
  await page.getByRole('button', { name: 'Zur Live-Ansicht' }).click();
  await expect(page.locator('[data-light="on"]')).toHaveCount(0);
  await page
    .getByRole('button', { name: 'Diagnose', exact: true })
    .first()
    .click();
  const position = page.locator('[data-position="hours_tens_1"]');
  await position.focus();
  await page.keyboard.press('Enter');
  await expect(page.locator('.selection')).toContainText('hours_tens_1');
  expect(await page.locator('[data-position] [filter]').count()).toBe(0);
  await expect(page.locator('[data-led-index]')).toHaveCount(75);
  await expect(page.locator('[data-position="antenna"]')).toHaveCount(1);
  await expect(page.locator('[data-position^="reserve_"]')).toHaveCount(21);
  await page
    .getByRole('button', { name: /Oberer Trennring, LED/ })
    .last()
    .click();
  await expect(
    page.getByLabel('Physischer Index', { exact: true }),
  ).toHaveValue(
    String(
      before.mapping.positions.find((p: any) => p.id === 'ring_upper')
        .ledIndices[6],
    ),
  );
  await page.getByRole('button', { name: 'Beleuchtung', exact: true }).click();
  await expect(page.getByLabel('Geschwindigkeit', { exact: true })).toHaveCount(
    0,
  );
  await page
    .getByRole('combobox', { name: 'Effekt', exact: true })
    .selectOption('rainbow');
  await expect(
    page.getByLabel('Geschwindigkeit', { exact: true }),
  ).toBeVisible();
  await expect(
    page.getByLabel('Farbton je Kalendertag', { exact: true }),
  ).toHaveCount(0);

  // Restore the temporary fixture so the shared simulator's other UI tests
  // keep their own profile/timezone preconditions.
  const current = await (await page.request.get('/api/v1/config')).json();
  const restored = await page.request.put('/api/v1/config', {
    headers: { 'X-CSRF-Token': csrf },
    data: { ...original, revision: current.revision },
  });
  expect(restored.ok()).toBe(true);
});
