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

## Task 03 – UI-Bereinigung und physisches 75-LED-Modell

Dieser Abschnitt ersetzt die oben genannten historischen 44-LED-/Fünf-Ring-Angaben für den aktuellen Stand. Weiterhin **1.0.0 Release Candidate**, keine physische Hardwareabnahme, kein Flash und kein ausgelöster Remote-CI-Lauf.

- `RHEINTURM_TEST_PORT=18085 scripts/check.sh`: vollständig erfolgreich. Host-CMake/CTest, **527.971 Core-Assertions**, 11 HTTP-/SSE-Integrationstests, Prozess-/Persistenztests, alle JSON-Schemata und aktuelle/alte Fixtures, npm ci, Svelte/TypeScript (0 Fehler, 0 Warnungen), Prettier, 3 Vitest-Tests, Vite-Produktion und **6 Playwright-Tests** auf Desktop/Mobile bestanden. Log: `artifacts/task03/check-final.log`.
- Zusätzlich geprüft: genau 75 physische Indizes, 39 logische Uhrpositionen, 21 standardmäßig schwarze Reserven, zwei Siebener-Ringe, Antennenfeuer; Locator für jeden Index gegen alle übrigen schwarzen Pixel; unabhängige Ring-/Antennenabschaltung; global Aus auch während Diagnose; Ringgröße/Mappingfehler; alte Referenzmigration, Erhalt angepasster Alt-Mappings, Idempotenz und Ablehnung eines nach Migration unzureichenden Ruhestrombudgets. RGB-/GRB-Übertragungsreihenfolge, MSB-Reihenfolge und PL9823-Pulslängen werden im gemeinsamen Core geprüft. Reine Ausgabeänderungen erhalten die bestehende Hardwarefreigabe.
- Browser: 75 einzelne Framebuffer-Leuchtsegmente in 63 SVG-Positionen, 21 Reservepositionen, Antennenfeuer, rückseitige Ring-LED über technische Einzelwahl erreichbar, effektabhängige Felder, unveränderte Preview-Isolation, Diagnose/Stopp, Restore, Revisionskonflikt und Offline/Reconnect. Helle aktive Navigation nach Sichtprüfung kontrastkorrigiert.
- `scripts/firmware.sh`: ESP-IDF 5.4.2, ESP32-S3, 8 MiB, eingebettete aktuelle Webassets, eigener PL9823-RMT/DMA-Adapter, Build und Größenbericht erfolgreich. Log: `artifacts/task03/firmware-build.log`. Die realen Pulslängen, Farbfolge, Signalintegrität, Versorgung, Laufzeitheap und DMA-Dauerbetrieb müssen weiterhin am Aufbau geprüft werden.
- Vier neue Vergleichs-PNGs in `docs/assets/task03/` über den gemeinsamen Browser aufgenommen (Desktop 1440×1000, Mobile 390×844, jeweils 2× Pixeldichte); Light/Dark, angehaltene Core-Vorschau 12:34:56 UTC. Frühere Task-02-Nachherbilder dienen als Vorherstand. Vergleich und Migrationsvertrag: [task03.md](task03.md). Desktop dunkel und Mobile hell zusätzlich als PNG visuell kontrolliert; die beiden übrigen Themes ebenfalls im Browser aufgenommen. Vergleichsansicht lokal unter `artifacts/task03/comparison.html`.

Zwischenläufe deckten alte Browser-Text-/Helligkeitserwartungen und einen zu schwachen Lightmode-Tabkontrast auf; korrigiert und erneut geprüft. Ein parallel gestartetes `npm ci` aus Host- und Firmwarepipeline entfernte vorübergehend Module des anderen Laufs; diese Befehle wurden anschließend sequenziell vollständig erfolgreich wiederholt. Ein überlappender Browserlauf belegte den Testport; veralteten eigenen Lauf beendet und auf freiem Port neu geprüft. Diese Zwischenfehler sind keine Hardwaretestergebnisse.

Die Firmware löscht auch den Rest einer zuvor längeren Datenkette, wenn im laufenden Betrieb ein kürzeres Altprofil übernommen wird. Die globale Abschaltung sendet schwarze Pixel; den unvermeidlichen Ruhestrom kann sie elektrisch nicht trennen. Restaurant-/Techniketagenbeleuchtung ist nicht implementiert. Ältere individuelle Schema-1-Mappings bleiben bewusst erhalten und müssen vor der Montage auf das neue Referenzprofil umgestellt werden.

Task-03-Zielbuild: `rheinturm.bin` **1.247.824 Byte**, Slot **3.997.696 Byte**, **2.749.872 Byte Reserve**. DIRAM statisch 117.587 Byte; separat ausgewiesenes IRAM 16.383 Byte. Das sind Build-/Linkerwerte, keine Laufzeitmessung.

## NodeMCU / ESP8266 – reduzierte PL9823-Testfirmware

Stand 05.12.2026. Separates Arduino-/PlatformIO-Projekt für NodeMCU 1.0 / ESP-12E,
kein Ersatz des ESP32-S3-/ESP-IDF-Ziels. Kein Gerät angeschlossen oder geflasht.
Aufbau und Bedienung: [esp8266-led-test.md](esp8266-led-test.md).

- `RHEINTURM_TEST_PORT=18086 scripts/check.sh`: vollständig erfolgreich.
  Zwei CTest-Ziele (bestehender Core und neue LED-Testlogik), 11 Simulator-API-Tests,
  Persistenztests, Schemata, Svelte/TypeScript (0 Fehler / 0 Warnungen), Prettier,
  3 Vitest-Tests, Vite-Build und **10 Playwright-Tests** erfolgreich.
  Log: `artifacts/esp8266/check-final.log`.
- Neue Coretests prüfen Rot/Grün unmittelbar vor und an den 500-ms-Grenzen,
  32-Bit-Millis-Rollover, Lauflicht samt Umlauf, Einzel-RGB/Weiß, Boot-Aus,
  explizites Aus, alle Helligkeitsstufen 0–100 %, das Löschen des Restframes bei
  kleinerer Anzahl sowie atomare Ablehnung ungültiger Anzahl, Helligkeit, Dauer
  und Muster. Derselbe C++17-Header wird im ESP8266-Ziel kompiliert.
- Vier neue Browserfälle (zwei Szenarien jeweils Desktop/Mobile) verwenden exakt
  die eingebettete HTML-Oberfläche mit **gemockter Geräte-HTTP-API**. Geprüft:
  Übernahme von Anzahl/Helligkeit/Tempo/Muster, schmale Darstellung ohne Überlauf,
  Fehlermeldung statt vorgetäuschter Abschaltung bei Transportfehler, Aus trotz
  ungültiger Eingabefelder und Reihenfolge Anwenden → Aus bei laufender Anfrage.
  Dies prüft weder den realen ESP8266-HTTP-Server noch physische LEDs.
- `scripts/esp8266.sh --check`: erfolgreicher ESP8266-Zielbuild ohne Einlesen
  lokaler WLAN-Zugangsdaten. PlatformIO Core 6.1.18, Plattform 4.2.1, Arduino-Core
  3.1.2, Xtensa GCC 10.3.0, FastLED 3.9.15, C++17. Statisch RAM **31.064 Byte**,
  Flash-Nutzungsbericht **310.543 Byte**. Log: `artifacts/esp8266/build.log`.
- `scripts/esp8266.sh`: normaler Zielbuild zusätzlich mit der ausdrücklich
  fiktiven Beispielkonfiguration erfolgreich. Die dafür temporär angelegte lokale
  Headerdatei wurde anschließend entfernt; keine echten WLAN-Zugangsdaten benutzt.
  Statisch RAM **31.092 Byte**, Flash-Nutzungsbericht **311.219 Byte**.
  Log: `artifacts/esp8266/build-example.log`. Keine Laufzeit-Heapmessungen.
- Shell-Syntax, clang-format, `git diff --check` sowie Git-Ausschluss des lokalen
  WLAN-Headers und der `.pio/`-Buildausgaben geprüft.

Der erste ESP8266-Build fand einen falschen `collectHeaders`-Overload-Aufruf;
auf die variadische API des verwendeten Arduino-Cores korrigiert und erfolgreich
neu gebaut. Python 3.12 meldet im unveränderten Framework-Tool `elf2bin.py` zwei
SyntaxWarnings zu Escape-Sequenzen; die Binärerzeugung ist erfolgreich. Die
bestehende Node-/Playwright-Farbvariablenwarnung betrifft nur Terminalausgabe.
Ein erster Repository-Prüflauf war ebenfalls erfolgreich, lief aber noch ohne
die anschließend ergänzten vier GUI-Fälle; maßgeblich ist der vollständige
abschließende Lauf mit zehn Browsertests.

Offen bleiben alle realen Hardwaretests: exaktes NodeMCU-Board/Flash und GPIO4,
PL9823-Farbreihenfolge und Pulszeiten, Pegelwandler/Versorgung/Strom/Erwärmung,
WLAN-Beitritt/Reconnect und DHCP-IP-Ausgabe, reale HTTP-Bedienung sowie Dauerlauf
unter WLAN-Last insbesondere bei 256 LEDs. Der ESP8266-Treiber sperrt Interrupts
während der Bitbanging-Ausgabe. Weder störungsfreie Ausgabe noch exakte
500-ms-Flanken unter Netzwerklast wurden auf Hardware nachgewiesen. Die
ESP32-S3-Firmware wurde für diese Ergänzung nicht erneut gebaut.

## 2026-12-22 – Dashboard und USB-WLAN-Profile

- `scripts/check.sh` vollständig bestanden. 2 CTest-Fälle, 11 HTTP-/SSE-Fälle,
  Persistenz, 2 Tests für das WLAN-Datenformat mit fiktiven Daten, JSON-Schemata,
  Svelte-Check ohne Fehler oder Warnungen, Prettier, 3 Vitest-Fälle, Vite-Build
  und 10 Playwright-Fälle auf Desktop und Mobilgeräten. Desktop dunkel und
  mobile Vorschau hell zusätzlich visuell kontrolliert.
- Der erste Lauf stoppte bei noch fehlendem `jsonschema`. Im erfolgreichen
  Durchlauf kam 4.23.0 über PYTHONPATH. Anschließend die Schemata auch mit
  der fertig installierten Projektumgebung geprüft.
- Parttool-Aufruf und Löschen der temporären Datei mit simuliertem Parttool
  geprüft. Git ignoriert die lokale `.env`. Deren primäres Passwort bestand
  die Längenprüfung nicht. Keine Profile auf Hardware übertragen.
- COM3 mit esptool 4.8.1 identifiziert. ESP32-D0WD-V3 Rev. 3.1 mit 4 MiB,
  inkompatibel zum S3-Ziel. Kein Flash geschrieben. WLAN-Beitritt, Wechsel,
  Reset, LED-Ausgabe und OTA auf dem Zielgerät bleiben ungeprüft.
- ESP-IDF 5.4.2 im Docker-Image `espressif/idf:v5.4.2`, ESP32-S3 mit
  8 MiB und eingebetteter Weboberfläche erfolgreich gebaut. App-Datei
  1.248.720 Byte, 69 % des kleinsten OTA-Slots frei. Partition `wifi_pair`
  bei 0x7d0000, Größe 4 KiB. Build ohne lokale WLAN-Daten.

## 2026-12-22 – separates Profil für ESP32 mit 4 MiB

- Beide Zielbuilds mit ESP-IDF 5.4.2 im Docker-Image `espressif/idf:v5.4.2`
  und frisch eingebetteter UI erfolgreich. Die IDF-Kommandos wurden im
  Container ausgeführt, das Frontend und die Einbettung in WSL.
- ESP32 mit GPIO 18 ausschließlich als Testwert, RMT ohne DMA. App 1.249.536
  Byte, beide OTA-Slots je 0x1e0000 Byte, 36 % frei. Image-Prüfsumme und
  Validierungshash laut esptool gültig. Fehlender GPIO im Build-Skript und
  GPIO 48 in der ESP32-CMake-Konfiguration erwartungsgemäß abgelehnt.
- S3-Standardbuild mit 8 MiB und RMT/DMA, App 1.250.352 Byte, 69 % frei.
- Die korrigierte lokale `.env` besteht die Format- und Längenprüfung für
  beide Netze. Keine Verbindungsprüfung. Boardbezeichnung und LED-GPIO für
  COM3 noch offen. Kein Flash, kein Test von WLAN-Wechsel, RMT, OTA oder
  Stromversorgung auf dem Gerät.
- `scripts/check.sh` abschließend erfolgreich mit 2 CTest-Fällen, 11 API-Tests,
  Persistenz, 2 WLAN-Formatprüfungen, Schemata, Svelte, Prettier, 3 Vitest-Fällen,
  Produktionsbuild und 12 Playwright-Fällen einschließlich simulierter ESP32-
  Profilanzeige auf Desktop und Mobilgeräten. Im ersten Lauf liefen beide
  Konflikttests beim Speichern in einen Timeout. Der Test wartet jetzt vor
  der Farbänderung auf den abgeschlossenen Import. Das Verhalten der UI bei
  Eingaben während eines laufenden Imports wurde nicht geändert.

## 2026-12-23 – USB-Flash ESP32 DevKit V1

- Vom Betreiber als DevKit V1 mit geplanter Datenleitung an GPIO 18 bestätigt.
  COM3 mit esptool 4.8.1 erneut als ESP32-D0WD-V3 Rev. 3.1 mit 4 MiB erkannt.
  Keine LEDs angeschlossen.
- Hauptprojekt Stand `3fa36b4`, ESP-IDF 5.4.2, Ziel esp32, GPIO 18 im
  Compileraufruf geprüft. App 1.249.536 Byte. SHA-256 der App-Datei
  `9f508157b37d7a48d67d2bafbf61ad88bf5cc23de8bcad292efd296822ab4530`.
  Bootloader, Partitionstabelle, OTA-Daten, App und beide frisch aus der
  lokalen .env erzeugten Profile per USB geschrieben. Alle fünf Bereiche
  durch esptool verifiziert. Kein vollständiges Löschen oder Flash-Backup.
- Rheinturm 1.0.0 startet. Bei der ersten beobachteten Initialisierung
  vollständige Funkkalibrierung, danach Beitritt zum Fallback-Netz und DHCP.
  Das Primärnetz war beim lokalen Windows-WLAN-Scan nicht sichtbar.
  Beim weiteren Reset zunächst ein abgebrochener Authentifizierungsversuch,
  anschließend Gerät wieder über HTTP erreichbar, MAC-Zuordnung bestätigt.
  Auth-Status meldet reale Hardware mit ausstehender Ersteinrichtung.
  Ausgeliefertes HTML, JS und CSS nach Dekompression per SHA-256 identisch
  zum lokalen Produktionsbuild.
- `scripts/check.sh` bestanden einschließlich 2 CTest-, 11 HTTP-/SSE-,
  2 WLAN-, 3 Vitest- und 12 Playwright-Fällen sowie Persistenz, Schemata,
  Svelte-Check, Formatprüfung und Build. Browserfälle liefen am Simulator.
- Offen bleiben Primärnetz-Beitritt, authentifizierte Bedienung am Gerät,
  LED-Signal, Stromversorgung, OTA und Dauerbetrieb.
