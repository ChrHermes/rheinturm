# Task 01 – Rheinturm v1.0

| Eigenschaft | Wert |
| --- | --- |
| Projekt | Rheinturm – Lichtzeitpegel |
| Task | `2026-11-29_task01` |
| Zielversion | `1.0.0` |
| Datum | 29.11.2026 |
| Zielplattform | ESP32-S3, WS2812-kompatible RGB-LEDs |
| Ausgangspunkt | Greenfield-Entwicklung |
| Ziel | Vollständige Firmware, Webinterface und Simulator |

## 1. Auftrag an Codex

Entwickle eine vollständige, lokal betriebene Steuerung für ein 3D-gedrucktes Modell des Düsseldorfer Rheinturms mit funktionierendem Lichtzeitpegel. Das Modell befindet sich noch im Bau. Die Software soll bereits jetzt unabhängig von der endgültigen Hardware vollständig entwickelt, gebaut und weitgehend getestet werden können.

Setze den gesamten nachfolgenden Pflichtumfang um. Liefere keine bloße Architekturstudie, kein UI-Mockup, keine Sammlung isolierter Beispiele und keine Platzhalter für Kernfunktionen. Der erste Release soll die geplante Version 1.0 sein. Arbeite intern in nachvollziehbaren, testbaren Etappen, aber höre nicht nach einem MVP auf.

- Untersuche zuerst das vorhandene Repository und beachte bestehende `AGENTS.md` und Projektkonventionen. Lege fehlende Strukturen an, ohne fremde Arbeit zu überschreiben.
- Arbeite eigenständig. Kläre offene Hardwareparameter über dokumentierte, austauschbare Board- und Mapping-Profile statt durch blockierende Rückfragen.
- Implementiere echte Funktionen, Tests, reproduzierbare Builds, Dokumentation und eine benutzbare Oberfläche. Keine produktiven Mock-Daten und keine simulierten Erfolgsmeldungen.
- Wähle kompatible, stabile Toolchain- und Bibliotheksversionen; pinne sie nachvollziehbar. Verifiziere die tatsächlich verwendeten APIs gegen die offiziellen Dokumentationen. Verwende keine ungebundenen `latest`-Abhängigkeiten.
- Halte größere technische Entscheidungen mit Begründung in `docs/architecture.md` fest. Weiche nur aus begründetem technischem Bedarf von diesem Task ab; dokumentiere jede Abweichung.
- Führe alle in der Umgebung möglichen Tests und Builds wirklich aus. Fehlende Hardware, Toolchain oder Berechtigungen transparent als nicht verifiziert ausweisen. Keine Ergebnisse erfinden.
- Keine Veröffentlichung, kein Flashen eines unbekannten Geräts, kein Push oder Tagging ohne entsprechende Freigabe. Lokal ein versioniertes Release-Kandidaten-Artefakt erzeugen, soweit möglich.

## 2. Ausgangslage und Hardware

Das Modell besteht aus mehreren gedruckten Turmsegmenten mit einzeln adressierbaren LEDs in den Bullaugen. Trennsegmente werden als beleuchtete Ringe ausgeführt. Alle Zeitleuchten und Trennring-LEDs sollen voraussichtlich eine gemeinsame serielle Datenkette bilden. Ein Ring kann aus einer oder mehreren RGB-LEDs bestehen. Der physische Aufbau darf von den Bullaugen des realen Turms abweichen.

Vorgesehen sind ein ESP32-S3 und WS2812 bzw. elektrisch und protokollseitig kompatible Substitute. Die Spannungsversorgung der LEDs erfolgt parallel, die Datenleitung von DOUT nach DIN seriell. Ein gemeinsames Bezugspotential ist erforderlich. Das endgültige LED-Modell, die LED-Anzahl, die Verkabelungsrichtung, der GPIO und die genaue ESP32-S3-Boardvariante sind noch nicht festgelegt.

### 2.1 Hardwarevertrag

- Eine adressierbare RGB-Datenkette als Standard. Andere physische Topologien sind nicht Teil von v1.0.
- RGB-Farben im gesamten Anwendungsmodell; Kanalreihenfolge (z. B. GRB/RGB) erst im LED-Treiber anwenden. Keine Annahme, dass beliebige RGBW- oder anders getaktete LEDs mit RGB-WS2812 in derselben Kette funktionieren.
- GPIO, Anzahl, LED-Protokoll/Farbreihenfolge, Strommodell und Mapping sind getrennt konfigurierbar. GPIO und Flashgröße über Board-Profil, nicht als beliebige unsichere Eingabe im UI. Unterstützte Pins anhand des konkreten Boardprofils prüfen.
- Entwicklungsreferenz: generisches ESP32-S3-DevKit-Profil mit mindestens 8 MiB Flash und zwei ausreichend großen OTA-App-Slots; konkrete Annahmen als vorläufig dokumentieren. Kein PSRAM-Zwang. Kleinere Flashvarianten nur unterstützen, wenn der vollständige Build und beide OTA-Slots tatsächlich passen. Keine Behauptung, dass das endgültige Board bekannt ist.
- Standardmäßig konservative Helligkeit und Stromgrenze. Das reale Netzteilbudget und die LED-Stromwerte müssen bei Inbetriebnahme bestätigt werden. In den Auslieferungsdefaults kein unlimitierter Weißtest. Solange das Hardwareprofil nicht bestätigt ist, keine normale Ausgabe an unbekannte Hardware; ein expliziter, niedrig begrenzter Inbetriebnahmetest ist möglich.
- Dokumentiere empfohlenen 3,3-V-auf-5-V-Logikpegelwandler (z. B. AHCT), gemeinsame Masse, serielle Datenleitung, Spannungsversorgung parallel, geeignete Einspeisepunkte, Abblockung und Datenleitungswiderstand. Keine pauschale Zusicherung, dass eine bestimmte Verdrahtung ohne Messung zuverlässig ist.
- Softwarestromlimit ist nur eine Schätzung, kein Ersatz für korrekt dimensioniertes Netzteil, Leitungen, Sicherungen oder Messungen. Bei der Inbetriebnahme reale Versorgung und Signalqualität prüfen.

## 3. Verbindlicher Funktionsumfang

| ID | Bereich | Pflichtumfang |
| --- | --- | --- |
| F01 | Uhr | Autonome 24-h-Lichtzeitpegel-Engine |
| F02 | LED-Mapping | Logische Positionen unabhängig von physischen LED-Indizes |
| F03 | Zeit | SNTP/NTP, Zeitzone, automatische Sommer-/Winterzeit |
| F04 | Netzwerk | WLAN-Setup, Reconnect, mDNS und Offline-Betrieb |
| F05 | Automatik | Tag-/Nachtprofile mit Zeitplan und manueller Übersteuerung |
| F06 | Licht | Farben, Helligkeit, Übergänge, Effekte und Presets |
| F07 | UI | Eigenständiges, modernes, responsives Webinterface |
| F08 | Digitaler Zwilling | Detailgetreue SVG-Modellzeichnung nach Projektbild, Live-Ansicht und interaktive Zeitsimulation ohne Hardware |
| F09 | Diagnose | Inbetriebnahme, Locator, Mapping-Editor, Testmuster |
| F10 | Updates | Authentifizierte OTA-Updates mit A/B-Rollback und USB-Recovery |
| F11 | Daten | Persistente Konfiguration, versioniertes Backup/Restore |
| F12 | Qualität | Hardwareunabhängige Tests, CI, reproduzierbare Builds |

## 4. Architektur und Technologie

### 4.1 Technologievorgabe

- Firmware: natives ESP-IDF, C++17 oder höher entsprechend der gewählten stabilen Toolchain, CMake und `idf.py`.
- LED-Treiber: offizielles Espressif-`led_strip`-Component, RMT mit DMA auf ESP32-S3, sofern die gewählte Kombination dies unterstützt. Keine Bit-Bang-Implementierung. Alternative Treiber nur bei dokumentierter technischer Notwendigkeit.
- Zeit: ESP-IDF SNTP und Systemzeit, POSIX-TZ-Regeln via `TZ`/`tzset`/`localtime_r` oder gekapseltes Äquivalent.
- Persistenz: NVS, versionierter Konfigurationsblob mit konsistentem Recovery-Konzept.
- Frontend: Svelte, TypeScript, Vite, CSS-Design-Tokens, SVG für den digitalen Zwilling. Keine schweren 3D-Frameworks für die primäre Ansicht.
- Webserver: ESP-IDF HTTP-Server; REST-API unter `/api/v1` und SSE für Live-Daten; dokumentierter Polling-Fallback. SSE-Clients dürfen niemals den LED-Loop blockieren.
- Webassets: komprimierte, statische Build-Artefakte in der App-Firmware eingebettet. Dadurch OTA und Rollback von UI und Firmware als gemeinsame Einheit. Kein separates LittleFS-Upload-Verfahren nötig. Falls später ein Dateisystem benötigt wird, nicht für die verpflichtenden UI-Assets verwenden.
- Native Tests: CMake/CTest mit einer geeigneten C++-Testbibliothek oder eigenständigem Testharness. Frontend: Vitest und Playwright.
- Simulator: native Host-Anwendung mit derselben C++-Core-Bibliothek, realer HTTP-API/SSE und virtuellen Adaptern. Host-Firmware-Kern auf macOS und Linux baubar. Browser-Frontend läuft auch getrennt im Vite-Devserver.

Die Entscheidung für ESP-IDF und eingebettete Assets ist eine Konkretisierung des ursprünglichen Arduino-/PlatformIO-Entwurfs zugunsten einer konsistenten OTA-Recovery-Strategie. PlatformIO kann optional ergänzt werden, ist aber keine Voraussetzung und darf keinen zweiten divergierenden Buildpfad erzwingen.

### 4.2 Zielstruktur

```text
rheinturm/
├── AGENTS.md
├── README.md
├── CHANGELOG.md
├── .gitignore
├── CMakeLists.txt                  # Host-Build (Core, Simulator, Tests)
├── core/
│   ├── include/rheinturm/
│   ├── src/
│   └── tests/
├── firmware/
│   ├── CMakeLists.txt              # ESP-IDF-Projekt
│   ├── sdkconfig.defaults
│   ├── partitions.csv
│   ├── main/
│   ├── components/
│   └── board_profiles/
├── frontend/
│   ├── src/
│   ├── tests/
│   ├── package.json
│   └── package-lock.json
├── simulator/
│   ├── src/
│   └── tests/
├── shared/
│   ├── schemas/
│   ├── fixtures/
│   └── api/
├── hardware/
│   └── led-mapping.example.json
├── scripts/
├── docs/
│   └── assets/
│       ├── rheinturm-model-reference.png
│       └── printables-ui-reference.png
├── sdk/
│   └── tasks/
│       └── 2026-11-29_task01.md
└── .github/workflows/              # oder äquivalente vorhandene CI
```

Struktur bei Bedarf anpassen, Kerntrennung und reproduzierbare Befehle beibehalten. Keine unnötige Microservice-Architektur.

### 4.3 Module und Verantwortlichkeiten

| Modul | Aufgabe |
| --- | --- |
| `ClockEngine` | Lokale Uhrzeit in sechs unäre Zifferngruppen übersetzen |
| `TimeService` | UTC, NTP, Zeitzone, Zeitgültigkeit, lokale Zeit |
| `LedMapping` | Logische Positionen, physische Indizes, Geometrie, Validierung |
| `ProfileScheduler` | Automatik, Tag-/Nachtprofil, manuelle Overrides |
| `EffectEngine` | Deterministische Farb- und Animationsberechnung |
| `FrameRenderer` | Logischen Frame erzeugen, Mapping, Helligkeit, Gamma/Stromlimit |
| `LedOutput` | Hardware- oder virtueller Ausgabeadapter |
| `DiagnosticService` | Kontrollierte Testmodi mit Ablaufzeit |
| `ConfigService` | Schema, Revisionen, Migrationen, atomare Anwendung/Persistenz |
| `NetworkService` | Provisioning, Reconnect, mDNS, Verbindungszustände |
| `UpdateService` | A/B-Update, Validierung, Boot-Healthcheck, Recovery |
| `ApiService` | HTTP/SSE, Authentifizierung, konsistente Zustands-Snapshots |

`core/` enthält plattformunabhängige Geschäftslogik ohne ESP-IDF-Header. Plattformadapter liefern Wall Clock, monotone Zeit, Storage, LED-Ausgabe und Systemfunktionen. Keine parallele Implementierung der Uhrlogik in TypeScript. Simulator und Firmware verwenden dieselbe Core-Bibliothek; das Frontend stellt deren Ergebnisse dar.

### 4.4 Laufzeitmodell

Uhrzeit nicht durch einen inkrementierten Sekundenzähler erzeugen, sondern aus der aktuellen gültigen Systemzeit ableiten. Rendering mit monotonic clock zeitgesteuert; 30 FPS als Standard für Animationen, bei statischen Frames unnötige Ausgaben vermeiden. LED-Ausgabe, HTTP, Wi-Fi, NTP und Flashoperationen sauber entkoppeln. Ein eindeutiger Eigentümer des LED-Treibers und ein serialisierter Config-/Mode-Update-Pfad verhindern Race Conditions. Konsistente Snapshots statt gemeinsam ungeschützt veränderbarer Objekte. Keine langen blockierenden Delays, kein Busy Loop, keine unbeschränkten Eventqueues oder Heap-Allokationen pro LED pro Frame.

## 5. F01 – Lichtzeitpegel

Der Lichtzeitpegel stellt keine dezimale Tageszeit im Sinne einer Zehn-Stunden-Uhr dar, sondern die gewöhnliche lokale 24-h-Zeit. Jede Dezimalziffer wird durch die Anzahl aktivierter Leuchten dargestellt (unäre Darstellung). Der originale Lichtzeitpegel nutzt 39 der insgesamt 62 Bullaugen für die Ziffern. Die restlichen Bullaugen haben Trenn-/Zusatzfunktionen; diese Anzahl ist keine Vorgabe für das Modell.

Logische Gruppen von oben nach unten:

| Gruppe | ID | Anzahl logischer Positionen |
| --- | --- | ---: |
| Stunden Zehner | `hours_tens` | 2 |
| Stunden Einer | `hours_ones` | 9 |
| Minuten Zehner | `minutes_tens` | 5 |
| Minuten Einer | `minutes_ones` | 9 |
| Sekunden Zehner | `seconds_tens` | 5 |
| Sekunden Einer | `seconds_ones` | 9 |
| Summe | | 39 |

Für einen Zahlenwert n sind exakt die ersten n Positionen der konfigurierten Aktivierungsreihenfolge einer Gruppe aktiv. Eine Null schaltet alle Positionen dieser Gruppe aus. Der Entwicklungsdefault zählt innerhalb einer Gruppe von oben nach unten; dies ist eine Modellkonvention und kann mit dem Mapping geändert werden. Kein BCD und keine binäre Darstellung. Jede Zifferngruppe bleibt unabhängig.

Beispiele für die Anzahl eingeschalteter Zeitleuchten pro Gruppe:

| Uhrzeit | H10 | H1 | M10 | M1 | S10 | S1 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `00:00:00` | 0 | 0 | 0 | 0 | 0 | 0 |
| `09:08:07` | 0 | 9 | 0 | 8 | 0 | 7 |
| `12:34:56` | 1 | 2 | 3 | 4 | 5 | 6 |
| `19:59:59` | 1 | 9 | 5 | 9 | 5 | 9 |
| `23:59:59` | 2 | 3 | 5 | 9 | 5 | 9 |

Trennpositionen werden getrennt von den Zeitleuchten modelliert. Mindestens fünf logische Trennringe sind im Referenzlayout vorgesehen: zwischen den beiden Zifferngruppen von Stunden, Minuten und Sekunden sowie zwischen Stunden/Minuten und Minuten/Sekunden. Optional mehrere getrennte Ringe an einer Grenze oder weitere Ergänzungspositionen. Die reale Stückzahl folgt dem späteren Mapping.

Original-inspiriertes Standardprofil: warmweiße Zeitleuchten und gelb-orange Trennsegmente; keine Pflicht zur millimetergenauen Nachbildung der Flugwarn- oder Ergänzungsleuchten. Optionales Minutensignal für die erste Sekunde einer vollen Minute und Stundensignal für die erste Minute einer vollen Stunde. Signal betrifft nur explizit zugeordnete Trennpositionen; z. B. alternative Farbe/kurze Akzentuierung, keine Änderung der Ziffern. Exakte Signaloptik ist eine Modellentscheidung; als solche dokumentieren. Standardmäßig Signale aus, separat aktivierbar, überlappende Signale mit definierter Stunden-Priorität.

## 6. F02 – Konfigurierbares LED-Mapping

### 6.1 Datenmodell

Unterscheide strikt:

1. Physische LED-Indizes `0..ledCount-1` in Datenkettenreihenfolge.
2. Logische Positionen mit stabiler ID und Rolle (`clock`, `separator`, `auxiliary`).
3. Aktivierungsreihenfolge innerhalb einer Zifferngruppe.
4. Vertikale Anordnung / Anzeigegeometrie des digitalen Zwillings.

Jede logische Position hat eine Liste physischer Indizes. Ein Ring mit mehreren LEDs wird damit als eine Position behandelt, kann aber auch im Diagnosemodus physisch einzeln geprüft werden. `clock`-Positionen erhalten `group` und `rank` (nullbasiert). `separator` erhält Grenz-ID und optionalen Signaltyp, `auxiliary` eine Rolle und in v1.0 eine statische oder ausgeschaltete Ausgabe. Physische Verkabelungsreihenfolge und vertikale Ordnung sind unabhängig.

Beispiel-Ausschnitt für eine einzige Ziffernposition und einen Ring; ausdrücklich kein vollständiges importierbares Mapping:

```json
{
  "schemaVersion": 1,
  "ledCount": 44,
  "positions": [
    {
      "id": "hours_tens_0",
      "role": "clock",
      "group": "hours_tens",
      "rank": 0,
      "ledIndices": [0],
      "y": 0.02
    },
    {
      "id": "separator_hours_digits",
      "role": "separator",
      "boundary": "hours_digits",
      "ledIndices": [2],
      "y": 0.08
    }
  ]
}
```

Ein vollständiges versioniertes Referenzmapping mit 39 Zeitleuchten und fünf einzelnen Ring-LEDs (44 physische LEDs) ausliefern, zusätzlich Testfixtures für umgekehrte Datenkettenrichtung, mehrpixelige Ringe und zusätzliche LEDs. 44 ist nur das virtuelle Entwicklungsprofil, nicht die endgültige Hardwarestückzahl.

### 6.2 Validierung und Bedienung

- Exakt 2/9/5/9/5/9 logische Ziffernpositionen, lückenlose eindeutige Ranks, stabile eindeutige IDs.
- Jede Position mindestens ein physischer Index, alle Indizes ganzzahlig im gültigen Bereich. Kein doppelter Index, auch nicht über Gruppen hinweg.
- Unzugeordnete physische LEDs bleiben schwarz; im Editor anzeigen und bestätigen lassen. Explizite sichere Obergrenze für `ledCount` (Entwicklungsziel 256 LEDs), Speicher-/Framebudget und Länge der Datenkette prüfen.
- Geometrie normalisiert und endlich; ungültige Gruppen, Rollen und Felder nicht stillschweigend akzeptieren. JSON-Schema und C++-Validierung konsistent halten.
- Mapping-Editor: Liste pro Gruppe, Index-/Bereichszuordnung, Ringpixelzahl, visuelle Zuordnung, Datenrichtung umkehren, Konflikte markieren, Preview und Reset zum Referenzmapping. Keine Vollständigkeitsannahme aus physischer Anzahl.
- Mapping vor Live-Anwendung validieren. Atomarer Wechsel einschließlich ggf. Treiber-Reinitialisierung. Alte Konfiguration bei Fehler erhalten; beim Wechsel Ausgänge sicher löschen, damit keine alten Pixel hängen bleiben. Persistenz erst nach erfolgreicher Anwendung.
- Im normalen Betrieb nur bestätigte Hardwareprofile verwenden. Ein Konfigurationsimport darf nicht automatisch eine neue physische Hardwarekonfiguration als bestätigt markieren, wenn LED-Parameter oder Mapping geändert wurden.

## 7. F03 – Zeit und Zeitzonen

- Intern UTC als absolute Systemzeit, lokale Zeit erst für Uhrdarstellung, Farbtag und Scheduler berechnen. Monotone Zeit für Animationen, Timeouts und Reconnect.
- Default `Europe/Berlin`, automatische Sommer-/Winterzeit. Auf ESP-IDF unterstützte IANA-Auswahlnamen explizit auf passende POSIX-TZ-Regeln abbilden (Berlin: `CET-1CEST,M3.5.0,M10.5.0/3`). Keine direkte Annahme einer vollständig installierten IANA-TZ-Datenbank. Sinnvolle vorgeprüfte Zeitzonen (mindestens UTC, Europe/Berlin, Europe/London, America/New_York, Asia/Tokyo) plus erweiterbare Zuordnung; optional validierter Expertenmodus für POSIX-TZ. Keine separate manuelle DST-Checkbox erforderlich.
- Mindestens zwei konfigurierbare NTP-Server, sinnvolle Defaults und regelmäßige Synchronisierung mit Retry/Backoff. Keine IP-/Internet-Abhängigkeit für UI und Uhr nach erfolgreicher Synchronisierung.
- Statusmodell: `unsynced`, `synced`, `holdover`, `manual`; zusätzlich letzte erfolgreiche Synchronisierung, Alter und Fehlerzustand. `holdover` bei verlorenem Sync/WLAN nach gültiger Zeit; Uhr läuft weiter, Genauigkeit kann mit der Zeit abnehmen. Display niemals scheinbar korrekt anzeigen, wenn keine gültige Uhrzeit bekannt ist.
- Nach vollständigem Stromverlust ohne NTP und ohne externe RTC ist die Uhrzeit nicht verlässlich wiederherstellbar. Zeitleuchten dann standardmäßig aus, eindeutiger Hinweis im UI, optional manuelles Setzen der UTC-Zeit via Browser/Datum. Persistierter letzter Sync ist Diagnoseinformation, kein Beweis für eine weiterhin gültige Uhrzeit. Der optionale manuelle Zeitwert muss plausibel sein und vom UI klar als ungenau markiert werden; NTP übernimmt bei nächster erfolgreicher Synchronisierung.
- Kein harter Neustart bei Syncverlust. Zeitsprünge korrigieren den Frame unmittelbar; keine nachträgliche Wiedergabe verpasster Sekunden. Die Sommerzeitumstellung muss automatisch korrekt springen bzw. die wiederholte Stunde darstellen.
- UI: lokale Zeit mit Sekunden, Datum, Zeitzone, Zeitquelle, letzte Synchronisierung, `Jetzt synchronisieren`, konfigurierbare NTP-Server und manuelle Notfallzeit.

## 8. F04 – WLAN, Provisioning und Offline-Betrieb

- Erststart ohne gültige WLAN-Zugangsdaten: temporärer, WPA2-geschützter Setup-AP mit eindeutiger SSID `Rheinturm-XXXX` und gerätespezifischem Zufallspasswort (z. B. über USB-Seriell bei Einrichtung verfügbar). Kein festes universelles Standardpasswort und kein unbegrenzter offener AP.
- Setup-Webseite mit WLAN-Scan, manuell eingebbarer/verborgener SSID, Passphrase und Verbindungsprüfung. Captive-Portal-Erkennung als Komfortfunktion, direkter AP-IP-Zugriff immer möglich. Eingaben für offene Netze bewusst bestätigen. Authentifizierung/Erstsetup gemäß Abschnitt 15.
- Neue WLAN-Daten erst dauerhaft übernehmen, wenn die neue Verbindung funktioniert; bei Fehlschlag bisherige Daten behalten und Setup weiter zugänglich machen. Netzwerkwechsel führt nicht zum Verlust von Farben, Mapping oder Presets.
- Normalbetrieb STA, DHCP und mDNS `rheinturm.local`; bei Kollision eindeutiger Suffix und im UI angezeigter tatsächlicher Name. IP-Adresse anzeigen. mDNS optional; Zugriff per IP bleibt möglich.
- Reconnect mit begrenztem exponentiellem Backoff und Jitter. Bei längerem Ausfall keine permanente offene Wiederherstellungs-SSID. Geschütztes, zeitbegrenztes Fallback-Setup oder explizit per dokumentiertem Recovery-Verfahren starten; bestehende Credentials beibehalten. Eine laufende Uhr nicht für WLAN-Scans anhalten.
- Netzwerkreset separat und bestätigt, löscht nur WLAN-Daten. Factory-Reset separat und deutlich gekennzeichnet. Beide im UI geschützt; zusätzlich dokumentierter lokaler USB-Recovery-Pfad, für Boardprofile mit geeigneter Taste optional ein bewusst langes Halten.
- Kein Cloudkonto, keine Telemetrie, keine extern geladenen Assets, kein Remotezugriff via Internet. Außer NTP/DNS und gewähltem WLAN keine externen Dienste für die Grundfunktion erforderlich.

## 9. F05 – Tag-/Nachtprofile

Zwei vollständige unabhängig konfigurierbare Lichtprofile (`day`, `night`), nicht bloß eine globale Farbe. Ein Profil enthält Farbwerte, Master-Helligkeit, Trennhelligkeit, Effekt, Effektparameter, Übergangsdauer und optionales vollständiges Ausschalten.

Betriebswahl: `auto`, `day`, `night`, `off`. Ein manueller Override muss eindeutig angezeigt werden und sich in `auto` zurücksetzen lassen. Persistenz: explizite Benutzerwahl bleibt nach Neustart erhalten; Diagnose und Zeitsimulation dagegen niemals persistieren.

- Default Nacht von 22:00 bis 07:00 (lokale Zeit), Tag im restlichen Zeitraum; beide Zeiten auf Minuten genau einstellbar. Dieser Default ist eine Designentscheidung, nicht eine Hardwarevorgabe.
- Nachtintervall halboffen `[start, end)`, sowohl über Mitternacht als auch am selben Tag korrekt. Bei identischen Zeiten Eingabe ablehnen, statt 0/24 Stunden stillschweigend zu interpretieren.
- Nach Zeit-/Zeitzonenänderungen direkt aus lokaler Zeit neu berechnen. Bei ungültiger Zeit konservatives Nachtprofil verwenden, Zeitleuchten bleiben dennoch aus, sofern keine Zeit bekannt ist.
- Tag-/Nachtwechsel sanft über konfigurierbare monotone Übergangszeit (0–5 s). Uhrziffern bleiben korrekt; weiche Ziffernübergänge separat optional, Default 0 ms. Falls aktiv, kurze sichtbare Übergänge und Ende exakt im Zielzustand.
- Globale Stromgrenze gilt unabhängig von Profil, Effekt, Off-Override oder Diagnose. Nach Rückkehr aus Diagnose den aktuellen regulären Zustand neu berechnen, nicht den alten eingefrorenen Frame.

## 10. F06 – Farben, Effekte und Presets

### 10.1 Rendering und Farbmodell

- RGB-Farben im Format `#RRGGBB`, Master-Helligkeit 0–100 %, getrennte Farbe und relative Helligkeit für Zeitleuchten und Trennsegmente. Optionale Farb-Overrides für Stunden, Minuten, Sekunden und Zusatzgruppen; ohne Override gilt die globale Zeitleuchtenfarbe.
- Standard-Tagprofil: warmweiß (`#FFF2DC`), Trennsegmente bernsteinfarben (`#FFA500`), 35 % Master-Helligkeit. Nachtprofil: wärmer (`#FFBD78`), gedimmte Trennsegmente, 8 % Master-Helligkeit. Diese Werte sind anpassbare Entwicklungsdefaults, keine Aussage über die Originalanlage. Die physische Ausgabe bleibt zusätzlich durch das bestätigte Hardware-/Stromprofil begrenzt.
- Renderreihenfolge explizit dokumentieren: gültige Uhrzeit → aktive logische Positionen → Effekt/Farbe → optionaler Übergang → Mapping → Helligkeit und ggf. Gamma-Korrektur → Stromlimit → finaler RGB-Frame → Kanalreihenfolge im Treiber. Farbtransformationen nur einmal anwenden. Unbenutzte Indizes bleiben schwarz. Global `off` schaltet alle Ausgänge aus.
- Ein Effekt darf im normalen Uhrenbetrieb ausschließlich aktive Zeitleuchten einfärben; Null bleibt aus. Trennsegmente können separat statisch, ausgeschaltet oder dem Effekt folgend konfiguriert werden. Zusatzpositionen werden separat behandelt und standardmäßig ausgeschaltet.
- Stromlimit in mA auf Basis konfigurierter Kanal- und Ruhestromwerte abschätzen; bei Überschreitung proportional alle RGB-Kanäle begrenzen, Rundung nach unten bzw. erneut verifizieren. Falls der geschätzte Ruhestrom das Budget bereits übersteigt, Profil ablehnen bzw. Ausgabe deaktivieren und Fehler anzeigen. Schwarz trennt nicht die Stromversorgung. UI zeigt geschätzten Strom, Limit und aktive Begrenzung, nicht vermeintlich gemessene Leistung.
- Profiländerungen können als temporäre, rein virtuelle Vorschau getestet werden. Live-Anwendung und Persistenz müssen bewusst ausgelöst werden. Ein Slider-Drag darf weder dauerhaft in NVS schreiben noch die HTTP-API mit ungebremsten Requests überlasten.

### 10.2 Verpflichtende Effekte

| ID | Name | Verhalten |
| --- | --- | --- |
| `solid` | Einfarbig | Statische, frei einstellbare Farben und Gruppen-Overrides |
| `daily_rainbow` | Daily Rainbow | Eine Tagesfarbe aus dem HSV-Farbkreis, deterministisch aus dem lokalen Kalenderdatum; Wechsel zu lokalem Tagesbeginn |
| `rainbow` | Rainbow | Langsam wandernder Farbverlauf entlang der vertikalen Positionen |
| `gradient` | Farbverlauf | Einstellbarer statischer Verlauf zwischen mindestens zwei Farben |

- Daily Rainbow: Hue-Schritt pro Kalendertag, Start-Hue und Sättigung einstellbar. Berechnung anhand des lokalen Kalenderdatums, nicht anhand der seit Boot vergangenen Zeit; gleicher Tag erzeugt nach Neustart dieselbe Farbe. Farbzyklus und Verhalten bei Zeitzonenwechsel dokumentieren. Ungültige Uhrzeit erzeugt keine angeblich korrekte Tagesfarbe; fallback auf Profilgrundfarbe.
- Rainbow: Geschwindigkeit, Richtung, Farbsättigung und optionaler räumlicher Hue-Abstand einstellbar. Phase aus monotoner Zeit, nicht aus Anzahl gerenderter Frames. Im Diagnosemodus definierte Testfarbe statt Effekt.
- Gradient: Verlauf anhand der konfigurierten vertikalen Geometrie, nicht anhand physischer Kettenindizes.
- Keine schnellen Blinkeffekte als Standard. Stunden-/Minutensignal unabhängig vom gewählten Effekt; globales Stromlimit und Off-Modus haben stets Vorrang.

### 10.3 Presets

Mitgelieferte unveränderliche Vorlagen: `Original-inspiriert`, `Monochrom`, `Daily Rainbow`, `Rainbow`, `Gradient`, `Ocean Blue`, `Christmas`. Vorlagen erzeugen/editieren Lichtprofile, verändern weder WLAN noch Uhrzeit noch Mapping noch Hardwarelimit. `Original-inspiriert` ist keine zugesicherte historische 1:1-Rekonstruktion.

Benutzer können eigene Presets speichern, umbenennen, duplizieren, anwenden und löschen. Anwendung wahlweise auf Tag- oder Nachtprofil; Vorschau vor Übernahme. Validierte Namen, stabile IDs, begrenzte Anzahl und Payload-Größe, z. B. 32 benutzerdefinierte Presets. Presets und Profile im Konfigurationsbackup enthalten.

## 11. F07 – Webinterface

### 11.1 Design und Navigation

Entwickle ein hochwertiges, modernes Control Center und keine Nachbildung der schlichten Printables-Oberfläche. Die vorhandene Printables-UI dient ausschließlich als Inspiration für Funktionen. Keine Übernahme fremden Quellcodes, Logos oder unverifizierter Fremdassets.

- Visuelle Sprache: technisch, ruhig, präzise; dunkles und helles Theme mit Systemautomatik und manueller Auswahl; warmes Amber als sparsamer Akzent; gute Kontraste, konsistente Abstände und Typografie. Systemschrift oder lokal eingebundene, korrekt lizenzierte Schrift. Keine CDN-Abhängigkeiten.
- UI-Sprache Deutsch, technische IDs und Code Englisch. Texte zentral organisieren, damit später Übersetzungen möglich bleiben. Keine Übersetzungsplattform oder vollständige Mehrsprachigkeit als Pflicht.
- Desktop: Navigation und Einstellungsbereich mit dauerhaft sichtbarer Turmansicht; Smartphone: kompakter Header, gut erreichbare Navigation, Turm mit sinnvoller Höhe und scrollbare Einstellungen. Kein horizontales Scrollen bei 360 px Breite. Keine winzigen Klickflächen.
- Die Turmdarstellung ist das visuelle Zentrum des Dashboards. Uhrzeit groß und gut lesbar, Statusinformationen kompakt, keine unnötigen Dashboard-Kacheln und kein dekorativer Chart ohne Informationswert.
- Keine Layoutsprünge durch Sekundenupdates. Tastaturbedienung, sichtbarer Fokus, semantische Controls, Labels und zugängliche Fehlermeldungen; Farbzustände zusätzlich textlich darstellen. `prefers-reduced-motion` respektieren; Simulation und Firmware-Beleuchtung sind getrennte Dinge.

| Ansicht | Inhalt und Aktionen |
| --- | --- |
| Dashboard | Digitaler Zwilling, lokale Uhrzeit/Datum, lesbare H/M/S-Gruppen, Zeitquelle, Profil, Betriebsmodus, Helligkeit, Verbindungsstatus, Schnellwahl Auto/Tag/Nacht/Aus |
| Beleuchtung | Tag-/Nachtprofile, Farbauswahl, Hex-Eingabe, getrennte Trennsegmente, Effektparameter, Presets, Vorschau, Anwenden und Speichern |
| Zeit & Automatik | Zeitzone, NTP, letzter Sync, manuelle Notfallzeit, Tag-/Nachtzeitplan, Signale |
| Diagnose | LED-Mapping, Testsequenzen, Locator, physische Indizes, geschätzter Strom, interaktive Turmansicht und Inbetriebnahme-Assistent |
| System | WLAN, Hostname/IP, Firmwareversion, Build/OTA-Status, Systeminformationen, Backup/Restore, Neustart, Netzwerkreset, Factory-Reset |

### 11.2 Bedienung und Zustände

- Alle Controls müssen an eine echte API gebunden sein. Keine funktionslosen Navigationselemente, Fake-Systemdaten, stummen Fehler oder Platzhalter für Pflichtfeatures.
- Entwurfszustand von angewandter Konfiguration und persistent gespeichertem Stand unterscheiden. Ungespeicherte Änderungen anzeigen, Verwerfen/Speichern anbieten. Konflikte mit einer zwischenzeitlich geänderten Revision explizit melden. Keine automatische Überschreibung durch SSE.
- Pending-, Loading-, Empty-, Error-, Offline-, Reconnect- und Recovery-Zustände ausarbeiten. Fehler nahe am betroffenen Feld; längere Operationen mit Fortschritt und verständlichen Meldungen. Gefährliche Aktionen getrennt von normalen Einstellungen, mit Bestätigung und konkreter Beschreibung der Auswirkungen.
- Live-Status bei Verbindungsausfall als veraltet markieren und Zeitpunkt des letzten Frames anzeigen. UI darf nicht behaupten, die echte Hardware sei online, wenn nur der Simulator erreichbar ist. Simulatorbanner in allen Ansichten.
- Browser unterstützt reine Vorschau ohne Zugriff auf reale LEDs: im Simulator vollständige Funktionen; bei verbundenem ESP32 liefert ein nebenwirkungsfreier Preview-Endpunkt virtuelle Frames. Kein Auslösen echter Diagnose oder Simulation allein durch Navigation oder Hover.
- Kompaktes statisches Assetpaket, Lazy Loading nur wenn sinnvoll; Cache-Control für versionierte Assets, HTML/API nicht veraltet ausliefern. Keine Service-Worker-Cache-Probleme nach OTA. Kompression und Content-Type korrekt behandeln. Firmware-/UI-Build-Version im Systembereich anzeigen.

## 12. F08 – Digitaler Zwilling und detailgetreue Rheinturm-Zeichnung

### 12.1 Verbindliche Referenzen und Gestaltungsziel

Die Hauptvisualisierung ist eine eigene, hochwertige, detailgetreue SVG-Zeichnung des konkreten 3D-Druck-Modells, nicht eine generische Fernseh-/Aussichtsturm-Ikone und nicht nur eine vertikale Liste von LEDs.

Referenzdateien (relativ zum Repository):

- `docs/assets/rheinturm-model-reference.png`: vom Auftraggeber bereitgestellte beschriftete Modellansicht aus dem Printables-Projekt; maßgebliche Vorlage für Silhouette, Proportionen und sichtbare Bauteile.
- `docs/assets/printables-ui-reference.png`: ursprüngliche Weboberfläche des anderen Projekts; ausschließlich funktionale Inspiration, kein Designziel.

Vor Implementierung die Modellreferenz visuell ansehen. Die sichtbare Gesamtform möglichst präzise in eine eigene Vektorzeichnung übertragen. Nicht die Beschriftung, Führungslinien oder weiße Bildfläche übernehmen. Keine fotorealistische Darstellung nötig; gewünscht ist eine elegante technische Frontansicht mit erkennbaren Details und moderater plastischer Schattierung. Referenzbilder bleiben Entwicklungsunterlagen; nicht als PNG-Hintergrund im produktiven UI verwenden. Keine fremden STL-Dateien oder weitere Bilder voraussetzen. Vor einer öffentlichen Weitergabe der Referenzbilder deren Lizenz klären.

Die Zeichnung muss folgende charakteristische Elemente wiedergeben:

| Bauteil | Visuelle Umsetzung |
| --- | --- |
| `Krone.stl`, `KroneRing.stl`, `DeckelSpitze.stl` | Kleine charakteristische offene Korb-/Kronenkonstruktion am oberen Antennenende; Ring und Streben erkennbar |
| `Spitze.stl`, `SpitzeUnten.stl` | Schlanke, rot-weiß markierte Spitze und nach unten breiter werdender grauer Antennenbereich; Markierungen anhand der Referenz |
| `Dach klein.stl`, `Dach gross.stl` | Zwei erkennbare, verschieden breite vorspringende Dachplatten und Zwischenaufbau |
| `RestaurantKpl.stl`, `TurmAdapter.stl` | Charakteristischer auskragender, nach unten schmaler werdender Restaurantkorb, dunkle Netz-/Strebenstruktur und Fensterflächen |
| `Terasse.stl` (Bezeichnung aus Referenz) | Umlaufende Terrasse/Übergang unterhalb des Restaurants und konischer Übergang zum Schaft |
| `Turmschaft 4.stl` bis `Turmschaft 1.stl` | Schlanker, nach unten breiter werdender Schaft mit den im Modell sichtbaren Segmentübergängen; Zeitleuchten als Bullaugen |
| `Kegelboden.stl`, `Befestigungsscheibe.stl` | Erkennbarer ausgestellter Sockel mit unterer Auflage und sichtbaren Fußdetails |

Das Referenzbild zeigt vier bezeichnete Schaftabschnitte. Spätere drucktechnische Unterteilungen, z. B. des oberen Schaftabschnitts, sind davon unabhängig. Die UI darf die endgültige Montage-, Ring- oder LED-Anzahl nicht aus der Anzahl dieser STL-Bezeichnungen ableiten. Mechanische Schaftfugen und logische Uhrzeit-Trennringe sind unterschiedliche Dinge. Die sichtbaren LED-Positionen und Trennringe folgen dem konfigurierten Mapping. Referenzlayout und endgültige Hardware können abweichen; keine aus einem Screenshot abgeleiteten verbindlichen Millimetermaße erfinden.

### 12.2 Implementierung und Grafikmodell

- Wiederverwendbare Svelte-Komponente `RheinturmView.svelte` mit internem SVG, festem `viewBox`, `preserveAspectRatio` und responsiver Höhe/Breite. SVG-Teilkomponenten oder strukturierte Pfadgruppen für Krone/Antenne, Dach, Restaurant, Terrasse, Schaft und Sockel. Stabile IDs für mechanische und logische Bereiche; eindeutige SVG-IDs auch bei mehreren Instanzen auf derselben Seite.
- Getrennte Layer: Grundkörper, architektonische Details, unbeleuchtete Bullaugen, aktive LED-Farben, Trennringe, optionale Zusatzpositionen, Diagnose-/Mapping-Overlays. Trennringe als schmale umlaufende Leuchtbänder visualisieren, mehrpixelige Ringe bei Bedarf als Teilbereiche; einzelne Bullaugen als klar abgegrenzte Lichtpunkte. Dezenter, begrenzter Glow um aktive LEDs; unbeleuchtete Punkte bleiben sichtbar, aber eindeutig dunkel. Kein dekorativer Glow für ausgeschaltete LEDs.
- Normalisierte Geometrie (`y` und ggf. optionale Geometrie-Metadaten) in zentralem versionierten Modell. Abbildung des normierten Lichtzeitpegelbereichs auf die SVG-Schaftkoordinaten dokumentieren. Mechanische Form ist ein Frontend-Asset; Positionen und physische Indexzuordnungen kommen aus derselben Mapping-Revision wie die Frames. Ringbreite und LED-Punktgröße proportional zur Schaftbreite gestalten. Keine doppelte hartkodierte logische Uhrlogik in SVG/TypeScript.
- UI erhält den finalen RGB-Frame nach Helligkeits- und Strombegrenzung sowie Gruppen-/Positionsmetadaten. Bei mehrpixeligen Positionen die Einzelwerte darstellen oder nachvollziehbar aggregieren; Aggregation in technischer Ansicht aufschlüsselbar. Bildschirmeindruck ist keine photometrische Messung; der Zwilling visualisiert die befohlene Ausgabe, nicht bestätigte physische Lichtemission. Keine automatische Behauptung, eine LED leuchte tatsächlich oder sei defekt: WS2812 liefert kein Feedback.
- Interaktion: Hover, Fokus oder Tippen zeigt Gruppe, Rolle, logische ID und physische Indizes. Im Dashboard dezente Bedienung; im Diagnose-/Mapping-Modus gezielte Selektion. Expliziter Button für realen Blinktest, nie bloß Klick/Hover ohne klaren Testkontext. Mobile Alternative als zugängliche Liste. Mit Screenreader verständliche Gesamtbeschreibung und Gruppenzustände; keine 256 obligatorischen Tabstopps.
- Gute Darstellung auf Hell-/Dunkeltheme und in schmalen Viewports; Zoom bei Bedarf über normale responsive Vektorskalierung. Kein Three.js, WebGL oder aufwändiges 3D-Modell für v1.0. Eine Explosionsdarstellung kann später ergänzt werden, ist aber kein Abnahmekriterium.

### 12.3 Darstellungs- und Simulationsmodi

1. **Live:** Firmware-/Simulator-Frame mit Zeit, Profil, Effekt, Status, Sequenz und Mapping-Revision. Echtzeitdarstellung, bei fehlender Verbindung klar als veraltet markiert. Tatsächlicher Datenstrom ist maßgeblich; keine unabhängige Browser-Uhr als angeblicher Live-Zustand.
2. **Virtuelle Vorschau:** Beliebiges gültiges lokales Datum und Uhrzeit, optional angehalten oder in Echtzeit/erhöhter Geschwindigkeit ablaufend, frei wählbare Profil-/Effektparameter. Schnellwahl `00:00:00`, `12:34:56`, `23:59:59`, Tag-/Nachtgrenzen und DST-Testfixtures. Keine Veränderung der echten Systemzeit, persistenten Konfiguration oder physischer LEDs. Mehrdeutige lokale Zeit beim DST-Rücksprung explizit über Offset oder UTC-Instant auflösen; nicht existierende Lokalzeit ablehnen. Vorschau-API mit validiertem Zeit-/Effektkontext; Simulator darf dafür eine separate virtuelle Zeitinstanz verwenden, dieselbe Core-Logik wie die Firmware.
3. **Diagnose:** Aktives Testmuster, ausgewählte Position/Index, restliche LEDs entsprechend Testframe. Physische Ausgabe nur im authentifizierten, explizit gestarteten und zeitbegrenzten Diagnosemodus.
4. **Mapping:** Überlagerung mit Gruppennamen, Rängen, Indizes und Konfliktmarkierung. Zuordnungen editierbar, Änderungen in separatem Entwurf bis zur validierten Übernahme. Wechsel zwischen schöner und technischer Darstellung ohne separate, divergierende Turmgrafik.

### 12.4 Abnahme der Zeichnung

- Die gesamte Silhouette ist ohne Textlabel eindeutig als Rheinturm in der gelieferten Modellvariante erkennbar. Kronenkorb, rot-weiße Spitze, Doppel-Dach, Restaurant mit Trägerstruktur, Terrasse, konischer Schaft und Sockel sind sichtbar; die Gesamtproportionen entsprechen der Referenz plausibel.
- Kein generisches Icon, kein eingebetteter Screenshot, keine nur angedeutete Spitze oder primitive rechteckige Restaurantplattform.
- Alle 39 logischen Uhrpositionen und sämtliche im Referenzmapping vorhandenen Trennringe erscheinen an der vorgesehenen Stelle. Umgekehrtes Mapping und mehrpixelige Ringe funktionieren ohne Änderung der Grundgrafik.
- Screenshot-Abnahme für Desktop (z. B. 1440 × 900) und Mobile (z. B. 390 × 844), jeweils mit Live-/Vorschau-Zustand und mindestens einem Diagnose-/Mapping-Zustand. Hell-/Dunkeltheme visuell prüfen. Screenshots erzeugen und tatsächliche grafische Qualität kontrollieren, nicht nur DOM-Existenz behaupten. Referenz und eigene SVG in `docs/ui.md` gegenüberstellen, Designentscheidungen und verbleibende Abweichungen dokumentieren.

## 13. F09 – Inbetriebnahme und Diagnose

### 13.1 Inbetriebnahme-Assistent

Schrittfolge: Board-/Treiberprofil prüfen → LED-Anzahl und Farbfolge festlegen → konservatives Versorgungsbudget bestätigen → einzelne LED testen → Datenrichtung und physische Reihenfolge prüfen → Gruppen/Ringe mappen → RGB-/Segmenttest → Uhrzeit-Test → Profil bestätigen und Normalbetrieb freigeben. Abschluss speichert bestätigte Hardwareparameter und Revision. Jeder Schritt kann erneut aufgerufen werden. Der Assistent ist auch vollständig virtuell testbar.

### 13.2 Testfunktionen

| Test | Verhalten |
| --- | --- |
| LED Locator | Genau einen physischen Index auswählen und kontrolliert hervorheben |
| Logischer Locator | Alle LEDs einer logischen Position oder Zifferngruppe markieren |
| Lauflicht | Jeweils eine LED in physischer Reihenfolge; Richtung/Geschwindigkeit wählbar |
| RGB | Rot, Grün, Blau separat; dient Prüfung der Farbfolge |
| Alle LEDs | Einfarbig und strombegrenzt; Weiß nur bewusst und begrenzt aktivieren |
| Segmenttest | Stunden, Minuten, Sekunden, einzelne Zifferngruppen, Trennringe, Zusatzgruppen getrennt |
| Zeit-Test | Explizit an der Hardware gewählte Testzeit anzeigen; Systemzeit bleibt unverändert |
| Belastungstest | Kurzzeitiger, strombegrenzter Frame mit geschätztem Strom und Limitstatus |

- Exklusive Diagnose-Session, klarer Banner und jederzeit erreichbare Stopp-Aktion. Diagnosezustand niemals persistieren. Default maximal 60 s, Belastungstest maximal 15 s, monotone Ablaufzeit und serverseitig begrenzte Verlängerung. Bei Sessionablauf, Verlust der Steuerverbindung (z. B. Lease-Timeout), Neustart oder Fehler automatisch zurück in normalen Uhrenbetrieb bzw. sicheren Off-Zustand, falls Hardwareprofil nicht bestätigt ist.
- Normalbetrieb und Diagnose teilen denselben Renderer und die gleichen harten Limits; keine Raw-Pixel-API, die Stromgrenze umgeht. Unbestätigtes Profil erlaubt nur expliziten niedrig begrenzten Einzeltest bzw. sicher begrenzte Inbetriebnahme nach bestätigtem Budget; keine unlimitierte Freigabe.
- Diagnose zeigt Uptime, Firmware-/Buildversion, Board, LED-Anzahl, Mappingstatus, WLAN RSSI falls verbunden, Zeitstatus, geschätzten Strom und relevante Laufzeitfehler. Keine simulierten Messwerte für Spannung, Strom, Temperatur oder LED-Gesundheit. Im Simulator virtuelle Werte eindeutig kennzeichnen bzw. als nicht verfügbar ausweisen.

## 14. F10 – OTA, Boot-Validierung und Wiederherstellung

### 14.1 OTA-Verfahren

- ESP-IDF Partitionstabelle mit `otadata`, `ota_0`, `ota_1`, NVS und erforderlichen Systempartitionen. App-Slots gleich groß und ausreichend für den vollständigen Firmware-/Webasset-Build. Buildzeitprüfung für Partitionsgröße und Firmware-Image. Referenz 8 MiB Flash, kein garantiert passender unbekannter Boardtyp.
- Authentifizierter Upload eines lokal gebauten Firmware-App-Images über die Weboberfläche. Binärformat, Chip-/Projektkennung, Hardwarekompatibilität, Versions-/Metadaten und Maximalgröße prüfen. ESP-IDF Image-Prüfungen verwenden; optional zusätzlicher veröffentlichter SHA-256 zur Integritätsprüfung. Ein Hash ohne vertrauenswürdige Quelle ist keine Signatur. Keine Aussage über kryptografisch authentifizierte Firmware ohne tatsächlich eingerichtete Signaturprüfung und Vertrauensanker.
- Streamen direkt in inaktiven Slot, begrenzte Puffer, kein komplettes Image im RAM. Transferabbruch und ungültiges Image dürfen den aktiven Slot nicht beeinträchtigen. Start des Updates nur mit gültiger Session und expliziter Bestätigung, parallele Updates/Reset/Config-Änderungen sperren. Diagnose beenden; während Update sicheren Zustand erhalten, Watchdog bedienen.
- Erst nach erfolgreichem Abschluss und Validierung Zielslot aktivieren. Vor Neustart UI informieren; nach Reconnect Version, Boot-/Validierungsstatus und eventuellen Rollback anzeigen. Keine Erfolgsmeldung allein aufgrund eines erfolgreichen Uploads.
- UI und Firmware als gemeinsame Release-Einheit. Kein separates Update der Webassets nötig. Keine Cloud-Update-Suche, kein externes Auto-Update als Pflichtfeature.

### 14.2 Boot-Healthcheck und Rollback

- Bootloader-Rollback explizit aktivieren. Neue App zunächst pending verification. Lokale Selbsttests für Konfigurationslesbarkeit/-migration, Core/Renderer-Initialisierung, API/Webassets und grundlegende Task-Gesundheit durchführen. Fehlendes WLAN, fehlende NTP-Antwort und noch nicht angeschlossene LEDs allein sind kein Bootfehler.
- Definierter begrenzter Validierungszeitraum; erst nach bestandenen Selbsttests neue App als gültig markieren. Bei reproduzierbarem Bootfehler oder Neustart vor erfolgreicher Validierung Rückkehr zum vorherigen funktionierenden Slot. Status und Grund soweit möglich erhalten und anzeigen. Keine endlosen Reboot-Schleifen.
- Bei Firmware-Rollback muss die vorherige Konfigurationsversion weiterhin lesbar sein. Vor Migration bisherigen gültigen Stand erhalten, neue Version in getrenntem revisionsbasiertem Slot vorbereiten, erst nach Boot-Validierung verbindlich aktivieren. Bei Rückkehr alter Firmware kompatiblen Stand auswählen. Nicht lesbare zukünftige Konfiguration nicht automatisch überschreiben. Dokumentiere Grenzen und überprüfe Rückwärtskompatibilität mit Fixtures; keine ungetestete Behauptung vollständiger Downgrade-Sicherheit.
- Manuelles Zurücksetzen auf vorherigen gültigen Slot anbieten, sofern eindeutig verfügbar und kompatibel. Nicht als garantiert verfügbare Funktion anzeigen, wenn kein gültiges vorheriges Image vorliegt. Vorherigen Slot nicht mit unvalidiertem Image verwechseln.

### 14.3 Recovery

Dokumentierter lokaler USB-Flash-Pfad mit exakt zum erzeugten Build passenden Flash-Offsets/Artefakten, `idf.py`-Befehlen und Bootloader-Modus für das Referenzboard. Anleitung für Initialflash, reguläres OTA, Recovery ohne WLAN und bewusst destruktiven Factory-Reset. Recovery soll nach Möglichkeit NVS erhalten; vollständiges Löschen separat als letzte Option kennzeichnen. Keine irreversiblen eFuse-/Secure-Boot-/Flash-Encryption-Aktionen automatisieren. Auslieferungsartefakte: App-Image für OTA, Erstflash-/Recovery-Artefakte, Partitionsinformation, Checksummen und Versionsmanifest. Physisches A/B-Rollback und Stromunterbrechung müssen später auf realem ESP32 verifiziert werden.

## 15. Querschnitt – API, Zugriffsschutz und Robustheit

### 15.1 API-Vertrag

Versionierte JSON-API unter `/api/v1`; dokumentierte Schemas und ein OpenAPI-Vertrag für REST, separates SSE-Protokoll. Simulator und Firmware bieten dasselbe API-Verhalten und dieselben Validierungsregeln, soweit keine physische Fähigkeit erforderlich ist. Beispielhafte verbindliche Ressourcen (Pfade dürfen bei dokumentierter gleichwertiger Struktur sinnvoll konsolidiert werden):

| Methode / Ressource | Zweck |
| --- | --- |
| `GET /status` | System-, Zeit-, Netzwerk- und Ausgabezustand |
| `GET /capabilities` | Unterstützte Effekte, Profile, Board-/Hardwaregrenzen, Simulator-Flag |
| `GET /config` | Bereinigte Konfiguration und Revision |
| `PUT /config` | Validieren und atomar übernehmen/persistieren mit erwarteter Revision |
| `POST /config/validate` | Nebenwirkungsfreie Konfigurationsprüfung |
| `GET /mapping` / `PUT /mapping` | Mapping lesen bzw. validiert übernehmen |
| `GET /frame` | Konsistenter aktueller Frame mit Mapping-Revision |
| `GET /events` | SSE mit Status, Frames, Konfigurationsrevisionen und Operationsstatus |
| `POST /preview` | Nebenwirkungsfreie virtuelle Frames |
| `POST /time/sync` / `POST /time/manual` | NTP anstoßen / manuelle Notfallzeit setzen |
| `POST /diagnostics/start`, `/heartbeat`, `/stop` | Exklusive zeitbegrenzte Diagnose |
| `GET /backup` / `POST /restore/validate` / `POST /restore` | Export, Prüfung, Import |
| `POST /network/scan`, `/configure`, `/reset` | WLAN-Setup und Netzwerkreset |
| `POST /update` / `GET /update/status` / `POST /update/rollback` | OTA und Updatezustand |
| `POST /system/restart` / `POST /system/factory-reset` | Bestätigte Systemaktionen |
| Authentifizierungsressourcen | Erstsetup, Login, Logout, Passwortänderung |

Die angegebenen Pfade sind relativ zu `/api/v1`. Profil-/Preset-Operationen können über die validierte Konfiguration erfolgen. Verwende klare Fehlercodes (`400`, `401`, `403`, `409`, `413`, `422`, `429`, `503` soweit zutreffend), maschinenlesbaren Fehlercode und lokalisierbare Beschreibung. Bei Revisionkonflikt `409`. Geheimnisse nie in Responses oder Logs. Lange Aktionen mit Operations-ID und abfragbarem Status, begrenzte Ressourcen und dokumentierte Timeouts.

Framevertrag mindestens: `sequence`, `mappingRevision`, `configRevision`, `timestampUtc` bzw. `null`, `timeState`, `localTime`, `operatingMode`, `activeProfile`, `outputEnabled`, `diagnosticState`, `pixels` als eindeutige RGB-Werte in physischer Indexreihenfolge, geschätzter Strom und Limitstatus. In Live-Ansicht unterscheiden zwischen berechnetem Ziel, tatsächlich an den Treiber übergebenem Frame und Hardware nicht verfügbar. Kein physisches LED-Feedback vortäuschen. Previewframes separat kennzeichnen und nicht als Live-SSE senden.

SSE: initialer Snapshot, Sequenznummern, Heartbeats und Reconnect mit vollständigem Resync. Begrenzte Clients, Backpressure mit Drop alter Frames zugunsten des neuesten vollständigen Frames. Maximal sinnvolle UI-Updatefrequenz, z. B. 10–15 FPS für Animationen, 1 Hz im statischen Uhrenbetrieb; Statusereignisse zeitnah. Firmware-Rendering davon unabhängig. Fallback-Polling darf nicht zu parallelen ungebremsten Anfragen führen. Mapping-/Frame-Revisionskonflikte im UI durch erneuten Abruf lösen.

### 15.2 Zugriffsschutz

- Lokal betriebene Anwendung für ein vertrauenswürdiges Heimnetz, nicht für Internetexposition. Kein Portforwarding/UPnP. Bei HTTP ohne TLS ist der Transport im LAN nicht Ende-zu-Ende verschlüsselt; diese Grenze klar dokumentieren. Kein Versprechen einer sicheren Nutzung in fremden WLANs. HTTPS mit sauberer Vertrauenskette wäre eine mögliche spätere Erweiterung.
- Ein lokaler Admin-Account, Erstsetup nur über gerätespezifisches Setup-Geheimnis bzw. expliziten lokalen Recovery-Modus. Kein offener First-User-Wins-Claim im normalen LAN. Zufällige Setup-Credentials über USB-Seriell; Admin muss eigenes Passwort setzen. Passwort niemals im Klartext persistent speichern; etablierte gesalzene KDF mit gemessenem praktikablen Aufwand auf dem Zielgerät. Begrenzte Loginversuche, Backoff, kryptografisch zufällige Session-Tokens, Ablauf/Logout. Keine externen Konten.
- Same-Origin-UI und API, keine allgemeine CORS-Freigabe. Schutz vor CSRF für zustandsändernde Operationen (Origin-Prüfung und Session-gebundener Token), Session-Cookie HttpOnly und SameSite; Secure-Flag nur bei HTTPS. Host-/Origin-Validierung passend zu IP, mDNS und Setup-AP gegen DNS-Rebinding. SSE ebenfalls authentifiziert. Keine Geheimnisse in URLs, LocalStorage, Logs, Testartefakten oder Default-Backup. Content-Security-Policy soweit mit gebündelten Assets praktikabel.
- Mindestens sämtliche schreibenden Endpunkte, Diagnose, WLAN-Informationen, Backup, OTA und Systemaktionen geschützt. Standardmäßig auch Konfiguration und Live-API authentifizieren. Simulator nutzt dieselbe Authentifizierungslogik oder einen explizit gekennzeichneten, nur an Loopback gebundenen Dev-Modus; kein produktiver Auth-Bypass. Nur erforderliche Setup-Ressourcen vor Authentifizierung zugänglich.
- Größen-, Typ-, Werte- und Ratenlimits, begrenzte Request-/Session-/SSE-Ressourcen, keine unkontrollierten Dateien oder benutzerdefinierten Code-/HTML-Effekte. Passwortänderung und sicherheitskritische Aktionen erfordern erneute Bestätigung. Factory-Reset und Recovery dürfen nur bewusst erfolgen.

## 16. F11 – Konfiguration, Backup und Wiederherstellung

- Versioniertes Schema (`schemaVersion`, monotone `revision`, explizite Defaults). Enthält Zeit-/NTP-Einstellungen, Automatik, Profile, Presets, Mapping, Hardware-/Stromprofil, Hostname und dauerhafte Betriebswahl. Temporäre Diagnose, Vorschau, Sessions, Framecounter und laufende Operationen nicht persistieren.
- Atomare Konfigurationsübernahme mit Validierung, Hardwareanwendungsprüfung, konsistentem NVS-Commit und erst danach bestätigtem Zustand. Bei Fehler alten gültigen Stand und sichere LED-Ausgabe wiederherstellen. Revisions-/Integritätsprüfung und mindestens einen letzten gültigen Stand vorhalten. Flash-Schreibvorgänge nur bei explizitem Speichern/echten dauerhaften Änderungen. Stromausfall während Speichern darf nicht zu einem unbrauchbaren Teilzustand führen.
- JSON-Backup mit Schema-/Firmwareversion, Konfigurationsrevision und Exportzeit (falls gültig). Standardexport ohne WLAN-Passphrasen, Admin-Passwort/-Hash, Session-Tokens, Setup-Geheimnisse oder andere Credentials. Netzwerkname optional, klar im Exportumfang ausweisen. Restore stellt deshalb keinen vollständigen Netzwerk-/Auth-Zustand her; Benutzer kann WLAN separat einrichten.
- Import zuerst als Dry-Run: Schema, bekannte Version, erlaubte Felder, Größen, Mapping, Zeit-/Effektwerte und Hardwarekompatibilität prüfen. Vorher-/Nachher-Zusammenfassung und Warnungen anzeigen; nach expliziter Bestätigung atomar übernehmen. Keine unbekannte neue Version stillschweigend ignorieren; Migrationen dokumentieren. Geänderte Hardwareparameter erfordern erneute Inbetriebnahmebestätigung, nie automatisch physisch aktivieren.
- Netzwerkreset, Konfigurationsreset und vollständiger Factory-Reset eindeutig unterscheiden. Factory-Reset setzt Konfiguration/Auth/WLAN zurück, löscht aber nicht versehentlich das aktive Firmware-Image oder die OTA-Partitionen. Recovery-Modus danach erreichbar. Bei beschädigter Konfiguration konservative sichere Defaults und sichtbare Fehlermeldung statt stillschweigender Übernahme unsicherer Werte.

## 17. F12 – Simulator, Tests und CI

### 17.1 Hardwareunabhängiger Entwicklungsmodus

- Host-Simulator auf macOS und Linux mit derselben C++-Core-Bibliothek, virtuellem LED-Ausgabeadapter, kontrollierbarer UTC-/monotoner Zeit und dateibasiertem persistentem Store. Standardmäßig Loopback-Bindung. Deterministische Fixtures und injizierbare Fehler: fehlendes WLAN/NTP, Zeitkorrektur, Storagefehler, Mappingfehler und simulierter Neustart.
- Browser-UI separat über Vite startbar, API-Proxy zum Simulator oder bewusst konfiguriertem ESP32. Kein zwingender Firmware-Flash für UI-Entwicklung. Frontend-Produktion und Devserver verwenden denselben API-Client und dieselben Komponenten.
- Simulator-OTA zeigt realistisch modellierte Zustandsübergänge und Fehlerszenarien, ausdrücklich als Simulation. Er kann keinen realen Flash, Bootloader oder physischen Rollback beweisen. Hardwarebezogene APIs melden capabilities/unsupported anstatt erfolgreiche echte Aktionen vorzutäuschen.
- Ein dokumentierter Startbefehl (z. B. `./scripts/dev.sh`) startet Simulator und Frontend; zusätzlich einzeln startbar. Kein externer Dienst, keine Cloud, kein Docker-Zwang. Abhängigkeiten installieren über dokumentierte reproduzierbare Schritte.

### 17.2 Pflicht-Testmatrix

| Bereich | Mindestens abzudeckende Fälle |
| --- | --- |
| ClockEngine | Alle 86.400 gültigen Tagessekunden gegen unabhängige Ziffern-Referenz prüfen; Gruppenlängen, Null, Maxima, Mitternacht und ungültige Werte |
| Mapping | Normal/reversiert, mehrere LEDs pro Ring, zusätzliche/unzugeordnete LEDs, doppelte/fehlende Indizes, ungültige Ranks/Rollen, Bounds, atomarer Wechsel und Rücknahme bei Fehler |
| Zeit | NTP-Erfolg/Fehler/Retry, Holdover, Kaltstart ohne gültige Uhrzeit, manuelle Zeit und anschließender NTP-Sync, Vor-/Rücksprung, Berlin-DST am 29.03.2026 und 25.10.2026, weitere unterstützte Zeitzonen |
| Scheduler | Tag/Nacht über und ohne Mitternacht, exakte Start-/Endgrenze, gleiche Zeiten abgelehnt, Off/manuell/Auto, DST, Profilwechsel nach Zeitsprung |
| Effekte | Solid, Daily Rainbow über Mitternacht und Neustart, Rainbow deterministisch bei injizierter Phase, Gradient unabhängig von Kettenrichtung, keine aktiven Null-Ziffern |
| Renderer | Helligkeit 0/100 %, RGB/Gamma, unbelegte LEDs schwarz, Limits bei unterschiedlichen Farben, Ruhestromfehler, Ringpixel, Übergänge, Off, Diagnose unter Stromlimit |
| Persistenz | Neustart, fehlerhafter/abgebrochener Schreibvorgang, beschädigter Blob, Revisionkonflikt, Migration, alter kompatibler Stand nach Rollback, keine Secrets im Export |
| API/SSE | Validierung, Auth/CSRF, Payloadlimits, Statuscodes, Backpressure, Reconnect/Resync, veraltete Mappingrevision, Mehrclient-Konflikte, Preview ohne Nebenwirkung |
| Diagnose | Locator genau richtiger Index, Gruppen, Lauflicht, Ablauf/Leaseverlust, Neustart, Off-/Safe-Zustand, keine persistente Diagnose |
| OTA | Simulator-/State-Machine-Tests: ungültiges Image/Größe, Abbruch, konkurrierende Aktionen, Boot-Check Erfolg/Fehler, Rollbackstatus, Konfigurationskompatibilität |
| UI | Desktop/Mobile, Hell/Dunkel, Login, Dashboard, Profile speichern/verwerfen, Presets, Zeitzone, Backup/Restore-Validierung, Diagnose stoppen, Mappingkonflikt, Offline/Reconnect |
| SVG-Zwilling | Richtige Anzahl/Zuordnung der Positionen, Framefarben, Ringpixel, stabile IDs, mehrere Instanzen, Live/Preview/Diagnose/Mapping, Fokus/Tastatur, Referenz-basierte Screenshotprüfung |

Tests müssen tatsächliche Assertions enthalten, nicht nur auf absturzfreie Ausführung prüfen. Golden Fixtures für Frame-/Mapping-Daten versionieren. Keine Flaky-Tests auf Basis realer Wartezeiten, wenn Fake Clock möglich ist. Tests für ungültige Eingaben und Grenzfälle als Pflicht, nicht nur Happy Path.

### 17.3 Build und CI

- Dokumentiere exakte Toolchain-Version, ESP-IDF-/Component-Locks, Node-Version, Frontend-Lockfile und Host-Abhängigkeiten. `npm ci` statt unkontrollierter Installationen. Build aus sauberem Checkout ohne vorherige generierte lokale Dateien.
- Skripte oder äquivalente dokumentierte Targets für Host-Build und Tests, Frontend-Dev/Build/Lint/Tests, Playwright, ESP32-S3-Firmware-Build und Release-Paket. Automatisiere Frontend-Build/Embedding im Firmware-Build bzw. in einem einzigen dokumentierten Orchestrierungsskript; stale Assets erkennen. Kein manuelles Kopieren von `dist` vor jedem Build.
- CI führt Host-Core-Tests, Frontend-Typecheck/Lint/Unit-Tests, Simulator-Integration, Playwright und ESP-IDF-Zielbuild aus. Falls vorhandene Repo-CI andere Konventionen nutzt, diese übernehmen. Kein echtes Gerät für CI erforderlich.
- Build-/Testlogs, Flash-/RAM-Verbrauch und App-Slot-Größe berichten. Auf Zielhardware später Heap/Stack, NVS, WLAN/LED-Timing und Temperatur der Installation prüfen. Keine fiktiven Performance- oder Coverage-Zahlen. Warnungen, bekannte Einschränkungen und nicht ausgeführte Tests offen angeben.

## 18. Dokumentation und Artefakte

Verbindliche Dokumentation, in Deutsch oder konsistentem technischem Englisch; README vorzugsweise Deutsch:

- `README.md`: Projektintro, Lichtzeitpegel-Prinzip, Screenshots, Quickstart für Simulator/UI, Firmware-Build, Flash, Konfiguration und Status der Hardwarevalidierung.
- `AGENTS.md`: Repository-Regeln, Architekturgrenzen, Befehle und Definition of Done; vorhandene Datei respektieren/ergänzen.
- `docs/architecture.md`: Komponenten, Datenflüsse, Zustandsmodelle, Rendering, Nebenläufigkeit, Speicher- und Update-Strategie, wesentliche Entscheidungen und Abweichungen.
- `docs/hardware.md`: Referenzboard, Pins, Versorgung, Pegelwandler, Verkabelung, Strombudget, Mapping, Inbetriebnahme. Finale Stückliste und GPIO als offen kennzeichnen, bis bestätigt.
- `docs/ui.md`: Design, Referenzbild, eigene SVG und deren Layer/Geometrie, Screenshot-Abnahme, Bedienung und Zugänglichkeit.
- `docs/api.md` bzw. `shared/api/openapi.yaml`: REST/SSE, Authentifizierung, Beispielpayloads, Simulatorvertrag.
- `docs/recovery.md`: Initialflash, Setup, OTA, Rollback, USB-Recovery, Resets und Auswirkungen auf Daten.
- `docs/testing.md`: Testmatrix, reproduzierbare Befehle, letzte tatsächliche Ergebnisse und offene reale Hardwaretests.
- `CHANGELOG.md`: Umfang v1.0, bekannte Grenzen. Version an zentraler Quelle ableiten; UI/Firmware/Release-Manifest konsistent.
- Release-Artefakte: OTA-App-Image, notwendige Erstflash-/Recovery-Dateien, Flash-Anleitung, Prüfsummen, Build-Manifest, Beispielmapping, Konfigurationsbeispiel ohne Secrets, Screenshots. Generierte Binärdateien nicht unnötig ins Git-Repository committen.

## 19. Arbeitsreihenfolge für Codex

Bearbeite die Etappen in einer zusammenhängenden Implementierung. Nach jeder Etappe lokale Tests und kurze nachvollziehbare Dokumentation. Keine erneute Freigabe zwischen Etappen nötig, solange keine externe/destruktive Aktion erforderlich ist.

1. Repository prüfen, Architektur-/Versionsentscheidungen dokumentieren, Build- und Testgerüst anlegen. Referenzbilder visuell auswerten.
2. Core: Uhr, Zeitabstraktionen, Mapping, Profile, Effekte, Rendering, Stromlimit, Config-Schema und Tests.
3. Host-Simulator mit realem API-Vertrag, Persistenz, virtueller Zeit und Diagnose.
4. Frontend und detailgetreue SVG-Zeichnung; Dashboard, Licht, Zeit, Diagnose, Mapping und System. Preview/Live sauber trennen. Playwright und visuelle QA.
5. ESP32-S3-Adapter für LED, NVS, WLAN, SNTP, HTTP/SSE, Auth und Boardprofil integrieren. Firmware-Image mit Webassets bauen.
6. OTA/Rollback/Recovery und Backup vollständig implementieren; Fehlerpfade und migrationssichere Konfiguration prüfen.
7. End-to-End-Abnahme, Tests/Builds aus sauberem Stand, Screenshots, Dokumentation und lokales v1.0-Release-Kandidatenpaket erstellen. Offene reale Hardwaretests explizit dokumentieren.

## 20. Definition of Done – v1.0

| ID | Abnahmekriterium |
| --- | --- |
| A01 | Alle 39 logischen Zeitleuchten werden für jede gültige Tagessekunde korrekt unär abgebildet; Uhrlogik läuft ohne UI/WLAN nach gültiger Zeitsynchronisation. |
| A02 | Vollständiges Referenzmapping und alternative Fixtures; Ringe mit mehreren LEDs und umgekehrte Verkabelungsrichtung funktionieren ohne Codeänderung der Uhrlogik. |
| A03 | NTP, automatische Sommer-/Winterzeit, konfigurierbare Server/Zeitzonen, Holdover und verständlicher Unsynced-Zustand sind implementiert und getestet. |
| A04 | Authentifiziertes WLAN-Setup, Reconnect, mDNS und getrennte Resets funktionieren im Zielcode; Simulator/Tests belegen Zustandslogik. |
| A05 | Tag-/Nachtprofile, Automatik über Mitternacht, manuelle Wahl, Off und sanfte optionale Übergänge funktionieren. |
| A06 | Alle vier Pflichteffekte, Farb-/Helligkeitseinstellungen, Presets und softwareseitiges Stromlimit sind implementiert; Uhr bleibt ablesbar. |
| A07 | Alle fünf UI-Ansichten sind benutzbar, responsiv, lokal ausgeliefert, deutschsprachig und ohne funktionslose Pflichtcontrols. |
| A08 | Detailgetreue eigene SVG entsprechend Modellreferenz; Live-Frames, virtuelle Vorschau, Diagnose und Mapping verwenden dieselbe Komponente; Desktop-/Mobile-Screenshots visuell geprüft. |
| A09 | Vollständiger Inbetriebnahme-Assistent, physischer Locator, Testmuster, Ablaufzeit, Mappingvalidierung und sicherer Rückkehrzustand vorhanden. |
| A10 | ESP32-Firmware enthält Webassets, zwei OTA-Slots und Boot-Validierung/Rollback-Code; Fehlerpfade getestet, USB-Recovery und passende Artefakte dokumentiert. Physische OTA-Abnahme separat offen, sofern kein Gerät verfügbar. |
| A11 | Revisionssichere Konfiguration, Export ohne Credentials, validierter Restore, Migration und Wiederherstellungsverfahren vorhanden. |
| A12 | Host-Build, Simulator und separat startbare UI funktionieren; native Tests, UI-Tests, Integration und ESP32-S3-Zielbuild ausgeführt oder mit konkretem Blocker ausgewiesen. |
| A13 | Zugriffsschutz, begrenzte Ressourcen, sicherer Diagnosebetrieb und Konfigurations-/Firmware-Updatefehler sind berücksichtigt; keine geheimen Daten in Logs/Artefakten. |
| A14 | Dokumentation, Buildbefehle, Versionsmanifest, Screenshots und Release-Kandidatenartefakte liegen vor; keine Pflichtfunktion ist lediglich TODO. |

### 20.1 Reale Hardware-Abnahme nach Fertigstellung des Turms

Die Softwareentwicklung darf nicht auf die noch fehlende Hardware warten. Die folgenden Punkte sind aber zwingend vor der Kennzeichnung als vollständig hardwarevalidiertes Release auf dem konkreten Gerät auszuführen:

- Finales ESP32-S3-Board, Flashgröße, GPIO, LED-Protokoll/Farbreihenfolge und tatsächliche Zahl/Anordnung der LEDs bestätigen.
- Pegelwandler, Stromversorgung, Einspeisung, gemeinsame Masse und Signalqualität prüfen; Spannungsabfall und reale Stromaufnahme bei begrenztem Belastungstest messen. Budget und Mapping anpassen.
- Erststart/Provisioning, RGB-/Locator-/Ringtest, vollständige Uhrdarstellung und Aus-/Wiedereinschalten mit/ohne WLAN prüfen.
- WLAN-Ausfall und Reconnect unter laufender Animation, Zeitabgleich und längerer Offline-Betrieb testen. Mehrstündiger Dauerlauf mit UI-Zugriff und Diagnose, auf Reset/Heap-/Stack-Probleme und LED-Flackern prüfen.
- Erfolgreiches OTA, abgebrochenes Update, Boot-Fehler mit A/B-Rollback und USB-Recovery zunächst auf einem Testaufbau kontrolliert prüfen; Konfiguration und UI-Version nach Rollback verifizieren. Keine unkontrollierten Stromunterbrechungen an einer unbekannten Installation.

Bis diese Punkte erledigt sind, lautet der Status **v1.0.0 Release Candidate – Software-Abnahme soweit möglich, Hardware-Abnahme offen**. Keine Freigabe als vollständig getesteter produktiver Hardware-Release allein aufgrund erfolgreicher Simulation oder eines Builds.

## 21. Nicht Bestandteil von v1.0

- Home Assistant/MQTT, Cloudsteuerung, externe Zugriffsservices.
- Externe RTC (z. B. DS3231), Lichtsensor und automatische sonnenstandsabhängige Dimmung.
- Vollständige Saison-/Kalenderautomatisierung, frei programmierbare Effekt-Engine, Benutzer-Skripte.
- Eigenständige detailreiche Restaurant-/Flugwarnlichtanimationen. Zusatzpositionen können bereits im Mapping definiert und statisch betrieben werden; eigene komplexe Steuerung später.
- Vollständige 3D-/Explosionsdarstellung, STL-Import oder millimetergenaue CAD-Projektion im Browser.
- Multi-Controller-/Multi-Tower-Betrieb, universelle RGBW-Unterstützung, physische LED-Fehlererkennung ohne zusätzliche Sensorik.
- Unbeaufsichtigte Internet-Updates, öffentliche Distribution, irreversible Secure-Boot/eFuse-Provisionierung.

## 22. Abschlussbericht von Codex

Am Ende einen konkreten Bericht liefern: implementierter Umfang nach F01–F12/A01–A14; gewählte Toolchain und Hardwareannahmen; relevante Architekturentscheidungen/Abweichungen; tatsächliche Build- und Testergebnisse einschließlich Fehlern und Blockern; Screenshot-/Release-Artefaktpfade; genaue Befehle zum Start von Simulator/UI, ESP32-Build, Erstflash und OTA; offene physische Abnahmepunkte. Keine bloße Wiederholung des Tasks. Der Auftrag ist die Umsetzung, nicht nur eine Planung.
