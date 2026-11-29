import { test, expect } from '@playwright/test';
test('Login, twin, preview, profiles, mapping and backup', async ({
  page,
}, info) => {
  await page.goto('/');
  await page.getByLabel('Admin-Passwort').fill('Ephemeral-test-only-123');
  await page.getByRole('button', { name: 'Anmelden', exact: true }).click();
  await expect(
    page.getByRole('heading', { name: 'Zeit wird Licht.' }),
  ).toBeVisible();
  await expect(page.locator('[data-position]')).toHaveCount(44);
  await page.getByLabel('Darstellung').selectOption('dark');
  await page.evaluate(() => scrollTo(0, 0));
  await page.screenshot({
    path: `../artifacts/${info.project.name}-live-dark.png`,
    fullPage: true,
  });
  await page.getByRole('button', { name: '12:34:56', exact: true }).click();
  await expect(page.getByText('VORSCHAU', { exact: true })).toBeVisible();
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
      name: info.project.name === 'desktop' ? 'Ocean Blue' : 'Christmas',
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
