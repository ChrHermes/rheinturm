# Rheinturm · Lichtzeitpegel

Lokales Control Center für ein 3D-Druck-Modell des Düsseldorfer Rheinturms. Sechs unäre Zifferngruppen zeigen die normale 24-Stunden-Zeit: beispielsweise 12:34:56 → 1/2/3/4/5/6 aktive Bullaugen. 75 physische PL9823: 39 Zeitleuchten, 21 Reserve-LEDs, zwei Trennringe mit je sieben LEDs und ein Antennenfeuer. Das elektrische Referenzmapping ist vorläufig; siehe [Task 03](docs/task03.md).

**Entwicklungsstand: 1.0.0 RC, Hardware-Abnahme offen.** Den detaillierten Abnahmestand und verbleibende Softwaregrenzen enthält [docs/testing.md](docs/testing.md). Kein Flash, Push, Tag oder externe Veröffentlichung wurde automatisiert.

![Desktop-Vorschau](artifacts/desktop-preview-dark.png)

## Simulator und Webinterface

Für den vorläufigen NodeMCU-/ESP8266-Aufbau gibt es eine separate
[PL9823-Testfirmware mit Mini-GUI](docs/esp8266-led-test.md): voreingestelltes WLAN,
LED-Anzahl, Helligkeit, Rot/Grün-Wechsel und weitere Testmuster. Sie wird mit
`scripts/esp8266.sh` separat gebaut und ersetzt die ESP32-S3-Firmware nicht.

Voraussetzungen: macOS/Linux, C++17, CMake 3.31.6, Ninja 1.11.1, OpenSSL 3 (macOS Homebrew), Python 3.12, Node 22.14.0, npm.

```sh
python3 -m venv .tools
.tools/bin/pip install cmake==3.31.6 ninja==1.11.1.3 jsonschema==4.23.0
cd frontend
npm ci
npx playwright install chromium
cd ..
./scripts/dev.sh
```

UI: http://127.0.0.1:5173 . Setup-Geheimnis erscheint ausschließlich im Simulator-Terminal; ein eigenes Admin-Passwort mit mindestens 12 Zeichen setzen. Der Simulator bindet nur Loopback, verwendet echte HTTP-/SSE-Verbindungen, virtuelle Ausgabe und die ausdrücklich als manuell gekennzeichnete Hostzeit. Zustand in `simulator.store`, Zugangsdaten separat in `simulator.store.auth`, mit Dateirechten 0600. Nie diese Dateien weitergeben.

Einzeln: `cmake -S . -B build -G Ninja && cmake --build build`, dann `./build/simulator` und `cd frontend && npm run dev`. Nach `npm run build` liefert der Simulator das Produktionsfrontend auch direkt auf http://127.0.0.1:8080 aus. Kein Cloudkonto, CDN, Docker oder Hardware-Flash erforderlich.

## Prüfen und Firmware bauen

```sh
./scripts/check.sh
# ESP-IDF außerhalb oder innerhalb .tools installieren:
git clone --branch v5.4.2 --depth 1 --recursive --shallow-submodules https://github.com/espressif/esp-idf.git .tools/esp-idf
IDF_TOOLS_PATH="$PWD/.tools/idf-tools" .tools/esp-idf/install.sh esp32s3
./scripts/firmware.sh
python3 scripts/release.py
```

Bei lokal fehlendem Python-Zertifikatsspeicher kann `SSL_CERT_FILE=/etc/ssl/cert.pem` verwendet werden, sofern diese Datei den gültigen System-Truststore enthält. TLS-Verifikation nicht abschalten.

`scripts/firmware.sh` baut das Frontend frisch und komprimiert alle Assets deterministisch in die App. Partitionstabelle: 8 MiB, zwei gleich große OTA-Slots mit je 0x3d0000 Byte. Referenz GPIO 48 ist **vorläufig**, siehe [Hardware](docs/hardware.md).

Für den klassischen ESP32 mit 4 MiB zusätzlich `esp32` mit dem IDF-Installer installieren. `./scripts/firmware.sh esp32 GPIO` baut das Hauptprojekt separat in `firmware/build-esp32`. GPIO durch die bestätigte Nummer der LED-Datenleitung ersetzen. [Bau- und Flash-Anleitung für 4 MiB](docs/recovery.md#klassischer-esp32-mit-4-mib). Das Release-Skript bleibt auf das S3-Profil beschränkt.

Für Primär- und Ersatz-WLAN aus der lokalen `.env` vorab `python3 scripts/wifi.py` ausführen und beim Erstflash die [USB-Anleitung](docs/recovery.md#wlan-aus-env) beachten.

Erstflash nach bewusster Boardprüfung: ESP-IDF-Umgebung laden, `cd firmware && idf.py -p PORT flash monitor`. **Dies wurde hier nicht ausgeführt.** Setup-AP/Geheimnis über USB ablesen. OTA: System → lokales App-Image → bestätigen. USB-Recovery, Offsets und Datenwirkungen stehen in [docs/recovery.md](docs/recovery.md).

## Bedienung

Dashboard, Beleuchtung, Zeit & Automatik, Diagnose, System. Entwürfe werden erst mit **Speichern** persistent. Virtuelle Vorschau beeinflusst weder reale Uhrzeit noch LEDs. Diagnose muss bewusst gestartet werden und endet bei Timeout/Leaseverlust. Unbestätigte Hardware erlaubt ausschließlich den stark begrenzten Einzeltest. `Aus` hat immer Vorrang. Bei unbekannter Uhrzeit bleiben die Zeitleuchten aus.

- [Architektur und Grenzen](docs/architecture.md)
- [HTTP-/SSE-Vertrag](docs/api.md)
- [UI und Referenzvergleich](docs/ui.md)
- [Testnachweis und physische Abnahme](docs/testing.md)

HTTP dient nur dem vertrauenswürdigen Heimnetz. Passwörter und Cookies sind auf dem Transport ohne TLS nicht Ende-zu-Ende geschützt. Kein Portforwarding/UPnP. Die PL9823-Kette liefert keinerlei physisches Licht- oder Fehlerfeedback. Stromwerte sind Schätzungen.
