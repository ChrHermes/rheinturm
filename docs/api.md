# API v1

Same-Origin-JSON unter `/api/v1`, maximal 64 KiB pro JSON-Request, maximal 256 LEDs. Standardmäßig sämtliche Daten außer Auth-Setupstatus geschützt. Loopback-Simulator hat keinen Auth-Bypass. Ein Admin, eine aktive Session, eine Stunde Laufzeit. Setup benötigt das gerätespezifische USB-/Terminalgeheimnis. `POST /auth/setup {secret,password}` bzw. `/auth/login {password}` liefert HttpOnly/SameSite=Strict-Cookie und `csrf`. Mutationen senden `X-CSRF-Token`; `GET /auth/session` liefert den Token nach Reload, nur mit gültiger Session. Origin muss zum geprüften Host passen; kein CORS. Login-Backoff bis 60 Sekunden, Passwörter 12–128 Zeichen. HTTP ohne TLS schützt nicht vor Mitschnitt im LAN.

## Ressourcen

| Methode | Pfad | Vertrag |
|---|---|---|
| GET | /auth/state | setupRequired, simulator |
| POST | /auth/setup, /auth/login | Session erstellen |
| GET | /auth/session | Sessiongebundener CSRF-Token |
| POST | /auth/logout, /auth/password | Logout bzw. currentPassword/password |
| GET | /status, /capabilities | Version, Zeitquelle, Uptime, unterstützte Funktionen |
| GET / PUT | /config | Schema-1-JSON, erwartete revision für PUT |
| POST | /config/validate | nebenwirkungsfreier vollständiger Dry-Run |
| GET / PUT | /mapping | PUT {revision,mapping} |
| GET | /frame | konsistenter aktueller Frame |
| GET | /events | authentifiziertes SSE |
| POST | /preview | {timestampUtc,config?}; UTC mit 2020–2100-Grenzen |
| POST | /time/manual | {timestampUtc}; manuell markiert |
| POST | /time/sync | Sync anfordern, asynchron auf Firmware |
| POST | /diagnostics/start | {type,index?,color?,duration?,group?,timestampUtc?} |
| POST | /diagnostics/heartbeat, /diagnostics/stop | Lease um 10 s verlängern / sofort stoppen |
| GET | /backup | {schemaVersion,firmwareVersion,exportedUtc,config,credentialsIncluded:false} |
| POST | /restore/validate | Backup prüfen, Vorher/Nachher und Warnung |
| POST | /restore | Backup plus confirmed:true, config.revision muss aktuell sein |
| POST | /network/scan, /network/configure, /network/reset | Scan, {ssid,password}, bewusstes Reset |
| GET | /network/status | Netzwerkzustand / Scanergebnis |
| POST | /update | Firmware: raw App-Image, X-Update-Confirm:yes, CSRF |
| GET | /update/status | Updatezustand |
| POST | /update/rollback | {confirmed:true,password}, vorheriger gültiger kompatibler Slot |
| POST | /system/restart, /system/factory-reset | {confirmed:true,password} |
| POST | /sim/fault | nur Simulator: storage, timeState |
| POST | /sim/time, /sim/ntp | virtuelle Zeit bzw. {available:boolean} |
| POST | /sim/update | Zustandsmodell: event=begin/complete/healthy/boot_fail/abort/invalid |

Diagnose: locator, chase, all, rgb, group, time, load. Unbestätigte Hardware nur locator. Standard 30 s, maximal 60 s, Belastung maximal 15 s; Lease 10 s. Color `#RRGGBB`, physische Ausgabe auf 8 % begrenzt und gemeinsamer Strombegrenzer. Aus hat immer Vorrang. Diagnose ist nicht persistent.

## Frames/SSE

Frame: sequence, mappingRevision, configRevision, timestampUtc|null, timeState, localTime, digits, operatingMode, activeProfile, outputEnabled, diagnosticState, pixels in physischer RGB-Reihenfolge, estimatedMa, limited, outputKind. Firmware ergänzt driverHealthy und submittedFrame für zuletzt tatsächlich an den Treiber übergebene Befehle. Auch submittedFrame ist kein physisches LED-Feedback. Vorschau: preview:true, sequence:0, timeState:preview, wird nie in SSE publiziert.

SSE beginnt unmittelbar mit vollständigem Frame, `id: <sequence>`, `event: frame`, `data: <json>`, Leerzeile. Vollständige Frames bei Reconnect, Sequenzlücken erlaubt, kein Delta-Replay. Maximal drei Host-/zwei Firmwareclients, 4 Hz, begrenzte Schreibzeit, keine unbeschränkte Warteschlange. Regelmäßige Frames fungieren zugleich als Heartbeat. Frontend-Polling ist sequenziell, bei Fehlern frühestens nach zwei Sekunden erneut.

Fehler: JSON `{error,code}` mit 400 (Payload), 401 (Session), 403 (CSRF/Origin/Passwort), 405 (Methode), 409 (Revision/Diagnose/Updatekonflikt), 413 (Größe), 422 (Validierung), 429 (Backoff), 503 (Storage/Capability). Unsupported-Aktionen dürfen nicht als physisch erfolgreich erscheinen. Simulator-Netzwerk-/OTA-Ergebnisse enthalten simulation:true. Keine Spannungs-/Temperaturmesswerte oder erfundene Signalstärken.

Task 03: Config-/Backup-Hüllschema bleibt 1, Standard-Mapping ist Schema 2 mit `provisional`, den zusätzlichen Rollen `reserve`/`beacon` und optionalen Ausgabeparametern `enabled`, `color`, `brightness`. Altbestand und Migration: [task03.md](task03.md). Standardframes enthalten 75 RGB-Pixel. Ringgruppen enthalten je sieben separat diagnostizierbare Indizes.
