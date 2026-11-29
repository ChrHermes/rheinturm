# Task 02 – Sichtbare Leuchten im digitalen Zwilling

Die Änderung ist ausschließlich in `frontend/src/RheinturmView.svelte` umgesetzt. Alle Ansichten verwenden weiterhin dieselbe SVG-Komponente. Turmkörper, ViewBox, Proportionen, Mapping, Bedienoberfläche und physische Ausgabe bleiben unverändert; keine neuen Einstellungen.

## Darstellung

- Dunkles Bullaugengehäuse: Radius 5 statt 2,5 SVG-Einheiten. Aktive Farbfläche: Radius 3,8 statt 1,8; heller, farblich getönter Kern mit Radius 1,5.
- RGB-Verhältnisse bleiben erhalten. Für einen nichtschwarzen Pixel mit maximalem Kanal `m` wird der sichtbare Spitzenkanal auf `255 × (0,78 + 0,22 × (m/255)^0,35)` angehoben. Derselbe Faktor gilt für alle drei Kanäle. Dadurch bleiben Farbe und Effekt erkennbar, auch bei sehr niedrigen Werten. Dies ist ausschließlich Bildschirmdarstellung, keine Änderung der übertragenen RGB-Pixel und keine photometrische Messung.
- Exakt schwarzer oder fehlender Pixel erzeugt weder Farbfläche noch Kern oder Glow; nur das dunkle Gehäuse bleibt sichtbar.
- Ringe besitzen ein 5,2 Einheiten breites dunkles Band statt des bisherigen 2,5-Einheiten-Streifens, darauf gesättigte Farbe, helle Mittellinie und weichen Glow. Mehrpixelringe behalten ihre getrennten physischen Teilbereiche.
- Zwei instanzspezifische SVG-Filter begrenzen die vertikale Ausdehnung der Halos. Bei den etwa 13 Einheiten Abstand im Referenzmapping bleiben die Leuchten voneinander getrennt. Die Filter ändern weder Geometrie noch logische Aktivierung.

## Vergleichsscreenshots

Vorher: Git-Stand `b586ccf`, unveränderte Komponente. Nachher: Task-02-Komponente. Identische Vorschau **12:34:56 UTC**, Referenzmapping mit 39 Bullaugen und fünf Ringen, Solid, **8 % Masterhelligkeit**, Zeitleuchten `#FFBD78`, Trennringe `#FFA500`. Ausschließlich flüchtiger Simulator-Teststand, keine reale Hardware. Die Vorschau ist angehalten; die separat angezeigte Live-Uhr darf zwischen Aufnahmen weiterlaufen.

Screenshots über den gemeinsamen T3-Browser aufgenommen, nach dem Wechsel der Komponente erneut mit identischen CSS-Viewports und Themes. Desktop 1440×1000, Mobile 390×844; Browser exportiert mit zweifacher Pixeldichte. Alle vier Nachher-Ansichten visuell geprüft: Kern und Farbfläche sind klar von dunklen Bullaugen unterscheidbar, Ringe sichtbar, keine verschmolzenen benachbarten Punkte und keine Änderung der Turmsilhouette.

| Ansicht | Vorher | Nachher |
|---|---|---|
| Desktop, dunkel | [PNG](assets/task02/before-desktop-dark.png) | [PNG](assets/task02/after-desktop-dark.png) |
| Desktop, hell | [PNG](assets/task02/before-desktop-light.png) | [PNG](assets/task02/after-desktop-light.png) |
| Mobile, dunkel | [PNG](assets/task02/before-mobile-dark.png) | [PNG](assets/task02/after-mobile-dark.png) |
| Mobile, hell | [PNG](assets/task02/before-mobile-light.png) | [PNG](assets/task02/after-mobile-light.png) |

| Vorher · Mobile, hell · 8 % | Nachher · Mobile, hell · 8 % |
|---|---|
| ![Vorher](assets/task02/before-mobile-light.png) | ![Nachher](assets/task02/after-mobile-light.png) |

## Prüfung

`RHEINTURM_TEST_PORT=18082 scripts/check.sh` prüft Host/Core, API, Persistenz, Schemata, Typecheck, Prettier, Vitest, Produktionsbuild und sämtliche Browserfälle. Das zusätzliche Szenario in `frontend/tests/e2e/lights.spec.ts` verwendet vom echten C++-Preview-Endpunkt berechnete rote/blaue Pixel bei **1 %** Masterhelligkeit: 26 aktive physische Pixel für 12:34:56, sichtbare Farbe/Kerne in beiden Themes, keine Licht-Layer bei Schwarz, unveränderte gespeicherte Konfiguration durch Preview, dunkle Live-Ausgabe bei unbestätigter Hardware und unveränderte Tastaturauswahl im Diagnose-/Mappingmodus. Beide Bildschirmgrößen durchlaufen dieses Szenario.

Im ersten Durchlauf änderte das neue Testszenario die temporäre Simulator-Zeitzone und störte dadurch eine Voraussetzung des folgenden vorhandenen UI-Tests. Das Szenario stellt seinen vorherigen Konfigurationsstand jetzt wieder her. Der abschließende vollständige Durchlauf ist maßgeblich; Log: `artifacts/task02/check-final.log`.

Kein erneuter Firmware-Build/Flash nötig für die isolierte Prüfung der SVG-Änderung. Ein zukünftiger Firmware-Build über `scripts/firmware.sh` bettet das neue Frontend regulär ein. Bestehende Task-01-Releasebinaries wurden nicht überschrieben.
