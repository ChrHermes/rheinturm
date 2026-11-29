# Architektur

## Entscheidungen

Gemeinsamer C++17-Kern (`core`) für ESP32-S3 und Host. `Service` kapselt API, Zugriffsschutz, Revisionsprüfung und Diagnose; `Controller` hält den serialisierten Betriebszustand. Funktionsgrenzen Uhr, Mapping, Profile, Effekte, Rendering und Zeit sind in der Core-Bibliothek gebündelt, statt für jede kleine Funktion eine eigene Klasse zu erzeugen. Svelte 5.59.2/TypeScript/Vite 6.4.6 dient nur der Darstellung und Bedienung. Keine Uhrziffernlogik im Browser.

ESP-IDF 5.4.2, offizielles `espressif/led_strip` 3.0.1 (RMT/DMA), mDNS 1.8.2. Aufgelöste Component-Versionen/Hashes: `firmware/dependencies.lock`. Verwendete API-Quellen:

- https://components.espressif.com/components/espressif/led_strip/versions/3.0.1/api
- https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/api-reference/system/ota.html
- https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/api-reference/protocols/esp_http_server.html
- Die mit v5.4.2 ausgecheckten Header für SNTP, NVS und mbedTLS (PBKDF2-HMAC-SHA256 `_ext`). Der tatsächliche Zielbuild prüft die Integration gegen diese Header.

## Datenfluss und Prioritäten

UTC → POSIX-Zeitzone → lokale Stunde/Minute/Sekunde → sechs unabhängige unäre Ziffern → Profil/Scheduler → Farbpalette/Effekt → Mapping → Gamma/Master-/Ringhelligkeit → proportionaler Strombegrenzer mit Abrunden → RGB-Pixel → Kanalreihenfolge ausschließlich im Treiber. `off` löscht alle Farben, auch Diagnose. Unbestätigte Hardware lässt ausschließlich explizite Einzeltests zu. Unbelegte Indizes bleiben schwarz.

Scheduler: Nachtintervall `[start,end)`, Mitternacht möglich, identische Grenzen ungültig. Ohne Zeit Nachtprofil und keine Zeitleuchten. Zeit aus Systemclock, keine inkrementierte Sekundenvariable. Monotonic clock steuert Rainbow-Phase, Diagnoselaufzeit, Lease, Reconnect und Profilübergänge. Profilwechsel interpolieren Palette/Helligkeit, während die aktuelle Ziffernmaske erhalten bleibt. Daily Rainbow: lokales Kalenderdatum als gregorianischer Tagesindex seit 1970, Start-Hue + Tagesindex × dailyStep modulo 360. Neustart verändert die Farbe nicht, Zeitzonenwechsel kann das Datum und damit die Farbe ändern.

Zeitquellen: unsynced nach Kaltstart, synced nach Callback, holdover nach WLANverlust bzw. überaltertem Sync, manual bei Notfallzeit. Fünf IANA-Namen werden explizit auf POSIX-Regeln übersetzt. Kein persistierter Zeitstempel gilt nach Stromverlust als gültige Zeit. Eine Preview verwendet einen separaten UTC-Instant und keine Änderung des Controllers.

## Laufzeit

Firmware besitzt einen LED-Task mit nominal 30 Hz. HTTP und asynchrone SSE-Tasks liefern vollständige Snapshots, keine Framequeue. Höchstens zwei SSE-Clients, 4 Hz mit Sockettimeout; kein Socketwrite im LED-Task. Simulator: cpp-httplib 0.18.3 mit acht Threads, drei SSE-Clients, 4 Hz, 2-s-Schreibtimeout. Reconnect beginnt stets mit vollständigem Frame. Sequenznummern dürfen Lücken haben. Frontend verwendet EventSource und sequenziellen Polling-Fallback, keine parallelen Pollschleifen.

Ein Mutex serialisiert Core-Zustand, POSIX-TZ und Konfigurationsänderungen. WLAN-Scan läuft asynchron. KDF arbeitet auf kopierten Eingaben außerhalb des Core-Mutex. Konfigurationsanwendung übergibt eine einzelne begrenzte Hardwareanforderung an den LED-Eigentümer und wartet höchstens zwei Sekunden; dieser löscht/Reinitialisiert die Kette. NVS-Commit läuft bei sicher schwarzer Ausgabe außerhalb des Core-Mutex. Reale Latenz dennoch messen; strikte Echtzeitgarantie wird nicht behauptet. JSON-basierte Frames und deren Heapbedarf sind ebenfalls auf der Hardware abzunehmen. Keine physischen Messdaten erfinden.

## Persistenz und Updates

Konfiguration Schema 1 mit monotoner Revision. Vollständige Validierung vor Anwendung; bei Speicherfehler bleibt der Controllerstand erhalten. Änderungen an Mapping oder elektrischen Parametern entziehen die Hardwarefreigabe. NVS alterniert zwei Blob-Keys, CRC/atomarer Commit über NVS; wählt beim Boot die höchste lesbare unterstützte Revision. Host: SHA-256-Integritätsumschlag, Tempdatei, Datei-/Verzeichnis-fsync, atomarer Rename, vorherige Generation. Host-Dateien im früheren einfachen Schema-1-JSON-Format bleiben lesbar. Credentials getrennt, PBKDF2-HMAC-SHA256 mit 100.000 Iterationen, kryptografischer 256-Bit-Salt und Session-/CSRF-Tokens. Aufwand auf Zielgerät noch messen. Ein Admin und eine aktive einstündige Session; neuer Login ersetzt die vorherige.

Webassets werden gzip-komprimiert in die App eingebettet. Beide OTA-Slots enthalten stets Firmware und zugehöriges UI. ESP-Imagevalidierung, Chip-/Projektprüfung, begrenztes Streaming in inaktiven Slot, Boot-Selbsttest und Rollback aktiviert. Kein Signatur-/Secure-Boot-Vertrauensanker und keine eFuse-Automatik. Config-/Backup-Schema 1 enthält jetzt Mapping-Schema 2. Die C++-Migration und Erhaltung individueller Alt-Mappings sind in [Task 03](task03.md) beschrieben. Unbekannte Versionen werden abgelehnt; beliebige zukünftige Downgrades sind nicht zugesichert.

## Bewusste Einschränkungen

V1 unterstützt genau eine RGB-WS2812-Kette, Boardprofil und fünf geprüfte TZ-Auswahlen. Weitere Board-/Flashvarianten benötigen Build und elektrische Abnahme. Simulator-Netzwerk und OTA sind als Simulation modelliert; keine echte Funk-/Flashfunktion wird behauptet. Physischer Rollback, Heap-/Stackverhalten, GPIO-/DMA-Timing und Versorgung erfordern Hardware. Weitere offene Software-Abnahmen werden in testing.md explizit geführt.
