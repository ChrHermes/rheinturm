# Changelog

## Unveröffentlicht

- Separates ESP32-Profil für 4 MiB mit zwei OTA-Slots, RMT ohne DMA, GPIO beim Build und Profilanzeige in der Diagnose.

- Dashboard, Anmeldung und Verbindungsstatus überarbeitet. Navigation und Modus melden die aktive Auswahl an Screenreader.
- Beide ESP32-Profile unterstützen zwei WLAN-Profile aus der lokalen `.env` über eine separate USB-Provisionierung.

## 1.0.0 – lokaler Release Candidate

- Gemeinsamer C++17-Uhren-/Mapping-/Effekt-/Renderingkern, Host-Simulator und ESP-IDF-Zieladapter.
- Svelte-Control-Center mit fünf Ansichten und eigener referenzbasierter Rheinturm-SVG.
- Versionierte Konfiguration, Backup/Dry-Run/Restore, Zugriffsschutz, Diagnose und Stromschätzung.
- RMT/DMA, SNTP, WLAN, mDNS, NVS und eingebettete UI; A/B-OTA mit Bootvalidierung.
- Native Tests, HTTP/SSE-Integration, Vitest, Playwright, reproduzierbare Skripte und CI.

Hardware-Abnahme und in docs/testing.md benannte Softwareprüfungen offen. Keine Kennzeichnung als hardwarevalidiertes Produktionsrelease.
