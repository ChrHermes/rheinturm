import { test, expect } from '@playwright/test';
test('Login, twin, preview, profiles, mapping and backup', async ({
  page,
}, info) => {
  await page.goto('/');
  await page.getByLabel('Admin-Passwort').fill('Ephemeral-test-only-123');
  await page.getByRole('button', { name: 'Anmelden', exact: true }).click();
  await expect(page.getByRole('heading', { name: 'Dashboard' })).toBeVisible();
  await expect(page.locator('[data-position]')).toHaveCount(63);
  await expect(page.locator('nav [aria-current="page"]')).toHaveText(
    'Dashboard',
  );
  await expect(page.locator('.mode-switch [aria-pressed="true"]')).toHaveCount(
    1,
  );
  await page.getByLabel('Darstellung').selectOption('dark');
  await page.evaluate(() => scrollTo(0, 0));
  await page.screenshot({
    path: `../artifacts/${info.project.name}-live-dark.png`,
    fullPage: true,
  });
  await page.getByRole('button', { name: '12:34:56', exact: true }).click();
  await expect(page.getByText('Vorschau', { exact: true })).toBeVisible();
  await page.evaluate(() => scrollTo(0, 0));
  await page.screenshot({
    path: `../artifacts/${info.project.name}-preview-dark.png`,
    fullPage: true,
  });
  await page.getByLabel('Darstellung').selectOption('light');
  await page.evaluate(() => scrollTo(0, 0));
  await page.screenshot({
    path: `../artifacts/${info.project.name}-preview-light.png`,
    fullPage: true,
  });
  await page.getByRole('button', { name: 'Beleuchtung', exact: true }).click();
  await page
    .getByRole('button', {
      name: info.project.name === 'desktop' ? 'Ozeanblau' : 'Weihnachten',
      exact: true,
    })
    .click();
  await expect(page.getByText(/Ungespeicherter Entwurf/)).toBeVisible();
  await page.getByRole('button', { name: 'Speichern', exact: true }).click();
  await expect(page.getByText('Konfiguration gespeichert.')).toBeVisible();
  await page
    .getByRole('button', { name: 'Zeit & Automatik', exact: true })
    .click();
  await page
    .getByRole('combobox', { name: 'Zeitzone', exact: true })
    .selectOption(info.project.name === 'desktop' ? 'Asia/Tokyo' : 'UTC');
  await page.getByRole('button', { name: 'Speichern', exact: true }).click();
  await page
    .getByRole('button', { name: 'Diagnose', exact: true })
    .first()
    .click();
  await page.getByRole('button', { name: 'Datenrichtung umkehren' }).click();
  await page.getByRole('button', { name: 'Mapping validieren' }).click();
  await expect(page.getByText('✓ Entwurf validiert')).toBeVisible();
  await page.evaluate(() => scrollTo(0, 0));
  await page.screenshot({
    path: `../artifacts/${info.project.name}-mapping-light.png`,
    fullPage: true,
  });
  const overflow = await page.evaluate(
    () => document.documentElement.scrollWidth > innerWidth,
  );
  expect(overflow).toBe(false);
  await page.getByRole('button', { name: 'System', exact: true }).click();
  await page.getByRole('button', { name: 'Backup herunterladen' }).click();
  await expect(
    page.getByRole('heading', { name: 'Backup & Wiederherstellung' }),
  ).toBeVisible();
});

test('diagnostics, restore validation, conflicts and reconnect', async ({
  page,
}) => {
  await page.goto('/');
  await page.getByLabel('Admin-Passwort').fill('Ephemeral-test-only-123');
  await page.getByRole('button', { name: 'Anmelden', exact: true }).click();
  await expect(page.getByRole('heading', { name: 'Dashboard' })).toBeVisible();
  await page
    .getByRole('button', { name: 'Diagnose', exact: true })
    .first()
    .click();
  await page.getByRole('button', { name: 'Test explizit starten' }).click();
  await expect(
    page.getByRole('button', { name: 'Sofort stoppen' }),
  ).toBeVisible();
  await page.getByRole('button', { name: 'Sofort stoppen' }).click();
  await expect(
    page.getByRole('button', { name: 'Sofort stoppen' }),
  ).toHaveCount(0);
  await page.getByRole('button', { name: 'System', exact: true }).click();
  await page
    .getByRole('textbox', { name: 'Backup-JSON' })
    .fill('{"schemaVersion":99}');
  await page.getByRole('button', { name: 'Import prüfen' }).click();
  await expect(page.getByRole('alert')).toContainText(
    'unsupported backup schema',
  );
  const backup = await page.evaluate(
    async () => await (await fetch('/api/v1/backup')).json(),
  );
  await page
    .getByRole('textbox', { name: 'Backup-JSON' })
    .fill(JSON.stringify(backup));
  await page.getByRole('button', { name: 'Import prüfen' }).click();
  const confirmImport = page.getByRole('button', {
    name: 'Geprüften Import bestätigen',
  });
  await expect(confirmImport).toBeVisible();
  await confirmImport.click();
  await expect(confirmImport).toHaveCount(0);
  await page.getByRole('button', { name: 'Beleuchtung', exact: true }).click();
  await page.getByLabel('Zeitleuchten Hex').fill('#AABBCC');
  await page.evaluate(async () => {
    const { csrf } = await (await fetch('/api/v1/auth/session')).json();
    const c = await (await fetch('/api/v1/config')).json();
    c.mode = 'night';
    await fetch('/api/v1/config', {
      method: 'PUT',
      headers: { 'Content-Type': 'application/json', 'X-CSRF-Token': csrf },
      body: JSON.stringify(c),
    });
  });
  await page.getByRole('button', { name: 'Speichern', exact: true }).click();
  await expect(page.getByRole('alert')).toContainText('revision conflict');
  await page.context().setOffline(true);
  await expect(page.getByText(/Offline · letzter Empfang/)).toBeVisible();
  await page.context().setOffline(false);
  await expect(page.getByText('Verbunden', { exact: true })).toBeVisible();
});

test('diagnostics show the classic ESP32 profile without DMA', async ({
  page,
}) => {
  await page.route('**/api/v1/status', async (route) => {
    const response = await route.fetch();
    const json = await response.json();
    json.board = { chip: 'esp32', flashMiB: 4, ledGpio: 18, dma: false };
    await route.fulfill({ response, json });
  });
  await page.goto('/');
  await page.getByLabel('Admin-Passwort').fill('Ephemeral-test-only-123');
  await page.getByRole('button', { name: 'Anmelden', exact: true }).click();
  await page.locator('nav').getByText('Diagnose').click();
  await expect(
    page.getByText('ESP32 · 4 MiB · GPIO 18 · RMT · PL9823.'),
  ).toBeVisible();
});
