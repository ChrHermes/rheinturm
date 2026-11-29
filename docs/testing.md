# Prüf- und Abnahmestand

Stand 29.11.2026. Lokaler **1.0.0 Release Candidate**, keine physische Hardware angeschlossen/geflasht. Alle nachfolgend als bestanden bezeichneten Befehle wurden tatsächlich auf macOS/Apple Silicon ausgeführt. CI für Linux/macOS und ESP32 ist definiert, ein entfernter CI-Lauf wurde nicht ausgelöst.

## Reproduktion

- `./scripts/check.sh`: Host-CMake/CTest, Simulator-HTTP-/SSE-Integration, Neustart-/Dateispeichertests, JSON-Schemata, `npm ci`, Svelte/TypeScript, Prettier, Vitest, Vite-Produktion, Playwright.
- `./scripts/firmware.sh`: frisches Frontend/Embedding, ESP32-S3-Build und `idf.py size`.
- `python3 scripts/release.py`: reale Binaries, Flashdateien, Dokumentation, Mapping, Konfigurationsbeispiel, acht Screenshots, Manifest/Checksummen. Keine Credentials.
- `cd frontend && npm audit`: zuletzt keine bekannten Schwachstellen nach gezielten Updates auf fest gepinnte kompatible Versionen.

## Tatsächliche Nachweise

| Bereich | Ergebnis / Assertions |
|---|---|
| Native Coretests | 521.840 Assertions: alle 86.400 Tagessekunden gegen unabhängige formatierte Ziffernreferenz, Null/Maxima/Bounds |
| Mapping/Rendering | Referenz/reverse/rings/extra-Fixtures; doppelte Indizes/Ranks/Rollen/Geometriefehler; freie Pixel schwarz, Ringpixel identisch, Richtung unabhängig; Stromlimit, Off, unsynced |
| Zeit/Scheduler/Effekte | Berlin-DST vorwärts/rückwärts 2026; fünf TZ-Regeln; alle 1.440 Minuten für beide Nachtintervallformen; deterministische Effekte, unveränderte Nullziffern, Profilübergangsende |
| API | 11 Integrationstests: Auth/CSRF/Host/Origin/Methode, Payloadlimit, Revisionskonflikt, atomare Ablehnung, Speicherfehler, Preview ohne Nebenwirkung, Backup ohne Secrets, virtuelles NTP/Holdover und OTA-Rollbackmodell, SSE-Snapshot |
| Persistenz | Echte Simulatorprozesse: Neustart, abgebrochene Tempdatei, beschädigter aktueller Stand, Rückkehr zur vorherigen Generation; Diagnose nicht wiederhergestellt |
| Schemata | Draft-2020-12-Schemata und fünf Config-/Mappingfixtures validiert; gruppenübergreifende Regeln zusätzlich in C++ |
| Frontend | Svelte/TypeScript 0 Fehler/0 Warnungen; Prettier bestanden; 3 Vitest-Assertionszenarien |
| Browser | 4 Playwright-Szenarien (2× Desktop/Mobile): Login, fünf Ansichten, 44 SVG-Positionen, Vorschau, Hell/Dunkel, Speichern, Zeitzone, Mapping, Backup, Diagnose-Stopp, Restore-Dry-Run, Revisionkonflikt, Offline/Reconnect |
| Firmware | ESP-IDF 5.4.2 / Xtensa GCC 14.2.0, ESP32-S3, RMT/DMA, Component-Locks, eingebettete gzip-Assets, zwei OTA-Slots; Build erfolgreich |

Zusätzlicher Build aus einem frischen `git archive` ohne vorhandenes `build`, `dist`, `node_modules`, Managed Components oder eingebettete Assets: `artifacts/clean-build.log` (installierte Werkzeugketten separat wiederverwendet). Der erste parallele Versuch traf einen bereits belegten Browser-Testport; der Testport ist jetzt konfigurierbar, damit getrennte Quellstände unabhängig prüfbar sind.

Detaillierte lokale Logs: `artifacts/check.log`, `artifacts/e2e-final.log`, `artifacts/firmware-build.log`, `artifacts/playwright.json`, `artifacts/npm-audit.json`. Native Golden-Daten: `shared/fixtures/frame-123456.json`. Screenshots: `artifacts/{desktop,mobile}-{live-dark,preview-dark,preview-light,mapping-light}.png`.

Fehler aus den ersten Durchläufen wurden behoben und erneut geprüft: Python-CA-Konfiguration, ESP-IDF-/mbedTLS-API-Namen, GCC-JSON-Vergleiche, exakte Browser-Locators, gegenseitige Sessionablösung bei parallelen UI-Tests (ein Admin/eine Session), Theme-Hoverkontrast und Offline-Erkennung bei bestehender SSE-Verbindung. npm-Abhängigkeiten nach Audit aktualisiert. Farb-/NO_COLOR-Warnungen des Teststarters betreffen nur Terminalausgabe.

## F01–F12 / A01–A14

| Kriterien | Implementierung und Abnahmegrenze |
|---|---|
| F01 / A01 | Gemeinsamer autonomer ClockEngine-Kern, alle Tagessekunden geprüft |
| F02 / A02 | Validiertes freies Mapping, Ringpixel, umgekehrte Richtung, Editor und Fixtures |
| F03 / A03 | SNTP-/POSIX-TZ-Adapter, UTC, manuell/unsynced/synced/holdover; Core und virtuelle Fehlerpfade geprüft; realer SNTP-Dauerbetrieb offen |
| F04 / A04 | WPA2-Setup-AP, individuelle USB-Credentials, Station/Reconnect, mDNS, getrenntes WLANreset im gebauten Zielcode; virtueller Netzwerkadapter getestet; Funkabnahme offen |
| F05 / A05 | Auto/Tag/Nacht/Aus, Minutenplan und Übergänge, Grenzen und Sprünge geprüft |
| F06 / A06 | Solid/Daily Rainbow/Rainbow/Gradient, Farben/Helligkeiten, Vorlagen/Benutzerpresets, Gamma/Stromschätzung |
| F07 / A07 | Fünf deutschsprachige responsive Ansichten, Auth, Entwürfe, API-Fehler und Verbindungszustände; Browserprüfungen bestanden |
| F08 / A08 | Eigene referenzbasierte SVG, gleiche Komponente in Live/Vorschau/Diagnose/Mapping, acht Screenshots; technische Frontansicht, keine CAD-Projektion |
| F09 / A09 | Inbetriebnahmeschritte, Locator, Gruppen-/Ringtest, Lauflicht, Farben, Zeit-/Belastungstest, Lease/Stopp; physische Bestätigung ausschließlich bewusst durch Benutzer |
| F10 / A10 | Gebautes A/B-Image mit UI und Bootvalidierung, authentifiziertes Streaming, USB-Recovery; Simulatorzustandsmodell geprüft; realer Flash/Rollback offen |
| F11 / A11 | Revisionsprüfung, NVS-Generationen/Host-Recovery, Dry-Run/Restore und credentialfreier Export; Schema 1 ist Erstversion, keine vorgetäuschte Migration historischer Schemas |
| F12 / A12 | Host-/Frontend-/Simulator-/Zielbuild und lokale Tests ausgeführt, CI-Datei liegt vor; Linux-/Remote-CI hier nicht ausgeführt |
| A13 | Begrenzte Clients/Requests/Sessions, Loginbackoff, PBKDF2, CSRF/Origin/Host, Hardwarefreigabe, Limits und Fehlerpfade; keine Internetfreigabe und kein physisches Feedback behauptet |
| A14 | Dokumentation, Beispielkonfiguration/-mapping, Releasepaket, Manifest und Screenshots vorhanden; reale Abnahme separat offen |

Die vorhandenen Assertions belegen die genannten Fälle, keine formale Vollverifikation oder vollständige Coverage jeder Kombination. Die Aufgabe nennt eine umfangreiche Testmatrix: insbesondere Bootloader-/NVS-Stromausfall, reale SNTP-Retry-Zeitabläufe, KDF-Laufzeit, Treiberfehler und gleichzeitige Last erfordern weiterhin Prüfung auf dem Zielgerät. Das virtuelle OTA-Zustandsmodell beweist keinen physischen Rollback. Maximales JSON-Mapping und Frame-Heapbudget bei 256 LEDs auf dem ESP sind noch nicht vermessen; 256 ist zunächst die logische Validierungsobergrenze. Keine erfundenen Performance-/Coveragewerte.

## Zwingende reale Hardwaretests

- [ ] Exaktes ESP32-S3-Board, 8-MiB-Flash, GPIO 48 bzw. angepasstes Profil, LED-Typ/Farbreihenfolge und Anzahl bestätigen.
- [ ] AHCT-Pegelwandler, Masse, Leitungen, Sicherungen, Widerstand und Abblockung prüfen; Signalform am entferntesten Pixel messen.
- [ ] Versorgung, Einspeisepunkte, Spannungsabfall, Strom-/Ruhestrommodell und Erwärmung unter begrenzter Last messen.
- [ ] Erstflash, Setup-AP-Ablauf/Passwort, versteckte SSID, schlechte Zugangsdaten, Station-Reconnect und mDNS prüfen.
- [ ] Einzel-RGB, Locator, Ring-/Gruppenmapping, Datenrichtung, Profilfreigabe, Off und Unsynced tatsächlich beobachten.
- [ ] NTP-Erfolg/Timeout/Retry, Offline-Holdover, Kaltstart ohne Zeit, manuelle Zeit und spätere NTP-Übernahme prüfen.
- [ ] Mehrstündiger Dauerlauf bei WLAN-/HTTP-/SSE-/Diagnoselast, Heap/Stack-Wasserstände, Watchdog, 30-Hz-Timing und DMA prüfen; PBKDF2-Aufwand messen.
- [ ] OTA-Erfolg, abgebrochener Upload, beschädigtes/falsches Image, Neustart vor Bootvalidierung, Bootfehler/Rollback und passende UI-/Konfigurationsversion kontrolliert prüfen.
- [ ] NVS-Schreibabbruch auf Testhardware, kompatibler Vorgängerstand, bewusste Resets und USB-Recovery unter Erhalt von NVS prüfen.

## Letzter Speicherbericht

Der genaue Bericht steht in `artifacts/firmware-build.log`; App-Slots je 3.997.696 Byte (0x3d0000), 8 MiB Referenzflash. Statische Linkerwerte sind keine Messung des Laufzeitheaps. Insbesondere der nahezu vollständig belegte separat ausgewiesene 16-KiB-IRAM-Bereich wird vom ESP-IDF-Linker akzeptiert; das kombinierte DIRAM-Budget und tatsächliche Laufzeitreserven müssen auf Hardware betrachtet werden.

Abschließender erfolgreicher Lauf: App-Binärdatei **1.235.968 Byte**. Slot **3.997.696 Byte**. **2.761.728 Byte Reserve**. DIRAM statisch 117.967 Byte. separat ausgewiesenes IRAM 16.383 Byte. Clean-Archive-Prüfung einschließlich komplett neuem ESP32-Build bestanden; keine zusätzlichen Buildblocker.

## Task 02 – Sichtbarkeit des digitalen Zwillings

Ausschließlich SVG-Leuchtendarstellung geändert: etwa doppelte Punktgröße, gesättigte Farbflächen/helle Kerne, begrenzte weiche Halos, breitere leuchtende Ringbänder und nichtlineare visuelle Belichtung für nichtschwarze Pixel. Keine Änderungen an Core, Treiber, Firmware-Helligkeit oder Uhrlogik.

Vergleich und technische Details: [docs/task02-leuchten.md](task02-leuchten.md). Acht vor/nach PNGs unter `docs/assets/task02/`, jeweils Desktop/Mobile und Light/Dark, identische angehaltene Vorschau 12:34:56 UTC bei 8 % Helligkeit. Nachher-Ansichten visuell im Browser kontrolliert.

Abschließender Befehl: `RHEINTURM_TEST_PORT=18082 scripts/check.sh`; Log `artifacts/task02/check-final.log`. Ergebnis: Host/Core (521.840 Assertions), 11 API-Integrationstests, Prozess-/Persistenztests, Schemata, Svelte/TypeScript, Prettier, 3 Vitest-Tests und Vite-Produktionsbuild erfolgreich; 6 Playwright-Tests erfolgreich (bisherige 4 plus Leuchtendarstellung bei 1 %, Schwarz ohne Glow, Primärfarberhalt, Preview-Isolation und Tastaturinteraktion auf Desktop/Mobile). Der erste Browserlauf deckte eine fehlende Wiederherstellung des temporären Testprofils auf; dies wurde korrigiert und die gesamte Suite erneut ausgeführt. Kein Hardwaretest/Flash und keine Änderung der bestehenden Releasebinaries.
