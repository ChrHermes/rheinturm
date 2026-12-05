# NodeMCU / ESP8266: PL9823-Test

Eigenständige, reduzierte Testfirmware unter `firmware-esp8266/`, unabhängig vom
ESP-IDF-Projekt für ESP32-S3. Keine Uhr, kein Mapping und kein OTA. Die Musterlogik
liegt in `core/include/rheinturm/led_test.hpp` (C++17); der Browser bedient nur die API.

## Anschluss

- NodeMCU 1.0 / ESP-12E, PlatformIO-Board `nodemcuv2` (Referenz: 4 MiB Flash).
  Tatsächliches Board vor dem manuellen Flash prüfen.
- **D2 = GPIO4** → 74AHCT125-Pegelwandler (3,3 → 5 V) → ca. 330 Ω in der
  Datenleitung → DIN der ersten PL9823. DOUT jeweils zur nächsten DIN.
- Gemeinsame Masse zwischen NodeMCU, Pegelwandler und LED-Versorgung.
- PL9823 an externen, geregelten 5 V, nicht am 3,3-V-Pin betreiben. Je LED lokal
  100 nF abblocken; am Ketteneingang einen passenden Pufferkondensator vorsehen.
  Sicherung, Kabel und Einspeisepunkte zur tatsächlichen Last passend auslegen.
  Die LED-Last nicht durch den NodeMCU-/USB-Pfad führen; externe 5 V bei separater
  USB-Versorgung nicht unkontrolliert mit dem Board-5-V-Pin verbinden.
- PL9823-Pinbelegung anhand des konkreten Bauteils prüfen. Datenreihenfolge ist
  **RGB**; einzeln Rot, Grün, Blau testen. Bei vertauschten Farben erst Typ und
  Verkabelung prüfen, gegebenenfalls die `RGB`-Vorlage im Treiber anpassen.

Mit einer LED und 5 % Helligkeit anfangen. Für die Versorgungsplanung konservativ
bis zu 60 mA pro vollweißer LED ansetzen, bis die tatsächlichen Bauteile vermessen
sind (75 LEDs: bis zu 4,5 A; 256: bis zu 15,36 A). Dies ist keine Strombegrenzung:
Die Firmware begrenzt die Helligkeit, misst aber keinen Strom. Aus schaltet die
Farbausgabe ab, nicht die Versorgung oder den LED-Ruhestrom.

## WLAN lokal eintragen und bauen

```sh
.tools/bin/python -m pip install platformio==6.1.18
cp firmware-esp8266/include/wifi.example.hpp firmware-esp8266/include/wifi.local.hpp
# wifi.local.hpp lokal bearbeiten: SSID und Passwort des 2,4-GHz-WLANs.
scripts/esp8266.sh
```

`wifi.local.hpp` und `.pio/` werden von Git ausgeschlossen. Zugangsdaten nicht in
Chat, Logs oder Dokumentation kopieren. Das erzeugte normale Firmwareimage enthält
die Zugangsdaten; deshalb auch dieses Image, ELF-Dateien und den gesamten normalen
Buildordner **nicht sichern, weitergeben oder veröffentlichen**. Der Build wird
nicht in das ESP32-Releasepaket aufgenommen. `WiFi.persistent(false)` verhindert
zusätzliches Speichern im SDK-WLAN-Konfigurationsbereich; Zugangsdaten bleiben
trotzdem Bestandteil des App-Images im Flash.

Reine Buildprüfung ohne lokale Zugangsdaten:

```sh
scripts/esp8266.sh --check
```

Diese Variante liest `wifi.local.hpp` nicht, enthält keine WLAN-Zugangsdaten und
verbindet sich nicht. Für einen nutzbaren Aufbau den normalen Build verwenden.
PlatformIO Core 6.1.18, ESP8266-Plattform 4.2.1 / Arduino-Core 3.1.2 und FastLED
3.9.15 sind für diesen Test festgelegt. Treiberreferenz:
[FastLED PL9823](https://github.com/FastLED/FastLED/blob/3.9.15/src/chipsets.h),
[Boarddefinition](https://docs.platformio.org/en/latest/boards/espressif8266/nodemcuv2.html).

## Manuelle Inbetriebnahme

Es wird kein automatischer Upload ausgeführt. Erst nach Board-, Port- und
Verdrahtungsprüfung den normalen Build manuell übertragen:

```sh
export PLATFORMIO_CORE_DIR="$PWD/.tools/platformio"
.tools/bin/pio run -d firmware-esp8266 -e nodemcu -t upload --upload-port /dev/cu.DEIN-PORT
.tools/bin/pio device monitor -p /dev/cu.DEIN-PORT -b 115200
```

Die serielle Ausgabe nennt nach erfolgreicher Verbindung die IP-Adresse, z. B.
`http://192.168.1.42`. Diese Adresse im Browser desselben LANs öffnen. DHCP statt
fester IP; kein zusätzlicher Access Point, kein mDNS. Bei fehlendem WLAN laufen
bereits gestartete Muster weiter, Verbindungsversuche erfolgen erneut. SSID und
Passwort werden nicht ausgegeben. Ein falsches WLAN muss lokal korrigiert und die
Firmware erneut übertragen werden.

Die Oberfläche arbeitet lokal ohne Cloud oder externe Assets. Keine Anmeldung,
HTTP ohne TLS: nur im vertrauenswürdigen Heimnetz verwenden, keine Internetfreigabe.
Schreibzugriffe benötigen den GUI-Header, und der Host muss der Geräte-IP
entsprechen. Das ersetzt keine Zugangskontrolle gegenüber Teilnehmern im LAN.

## Bedienung und Grenzen

- LED-Anzahl 1–256, Helligkeit 0–100 %, Schrittdauer 50–5000 ms, Standard 500 ms.
- Muster: Aus, Rot/Grün gemeinsam im Wechsel, Rot, Grün, Blau, Weiß, rotes Lauflicht.
- Nach Neustart: eine LED konfiguriert, 5 %, 500 ms, **Aus**. Beim Boot werden
  zunächst 256 schwarze Pixel gesendet, um eine vorher längere Kette zu löschen.
- Anwenden übernimmt alle Felder zusammen; ungültige Werte ändern nichts.
  Lauflicht und Wechsel beginnen beim Anwenden wieder mit ihrem ersten Schritt.
- Alle LEDs aus funktioniert unabhängig von ungültigen Formulareingaben. Ein
  bereits laufendes Anwenden wird vor dem Aus-Befehl abgearbeitet. Ohne bestätigte
  Antwort meldet die GUI den LED-Zustand als unbekannt.
- Bei kleinerer Anzahl wird der zuvor angesteuerte Rest einmal schwarz gesendet.
  Maximal 256 LEDs anschließen; LEDs darüber hinaus können nicht gelöscht werden.
- Einstellungen nur im RAM. Mehrere Browser bedienen denselben Gerätezustand;
  die zuletzt bestätigte Aktion gilt. Andere offene Seiten aktualisieren sich
  erst beim Neuladen oder bei ihrer nächsten Aktion.

FastLED verwendet ausdrücklich das PL9823-Protokoll, keinen WS2812-Ersatz.
ESP8266-Ausgabe ist Bitbanging auf GPIO4; Interrupts werden während einer Übertragung
gesperrt. 256 Pixel benötigen ungefähr 10,5 ms reine Datenzeit. Es wird nur bei
geänderten Frames oder Einstellungen gesendet; Prüfung der Muster etwa alle 20 ms.
HTTP/WLAN können zusätzliche Verzögerungen verursachen. Dies ist ein Testaufbau,
kein Nachweis störungsfreier Echtzeitausgabe unter WLAN-Last.

Vor Hardwareabnahme offen: reale Farbreihenfolge, Pulszeiten/Signalpegel, Versorgung,
WLAN-Verbindung/Reconnect, Bedienung über echte HTTP-Verbindungen und Dauerlauf mit
der tatsächlich angeschlossenen Kette. Softwaretests ersetzen diese Prüfung nicht.
