import { defineConfig } from '@playwright/test';
export default defineConfig({
  testDir: 'tests/e2e',
  workers: 1,
  timeout: 30000,
  use: { baseURL: 'http://127.0.0.1:8080', trace: 'off' },
  webServer: {
    command: 'python3 ../scripts/e2e-server.py',
    url: 'http://127.0.0.1:8080/api/v1/auth/state',
    reuseExistingServer: false,
  },
  reporter: [
    ['list'],
    ['json', { outputFile: '../artifacts/playwright.json' }],
  ],
  projects: [
    { name: 'desktop', use: { viewport: { width: 1440, height: 900 } } },
    { name: 'mobile', use: { viewport: { width: 390, height: 844 } } },
  ],
});
