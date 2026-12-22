# Setup, OTA und USB-Recovery

## Erstflash ESP32-S3 mit 8 MiB

Kein angeschlossenes Gerät wurde geflasht. Vor Ausführung Board, Flashgröße und serielle Schnittstelle prüfen. `./scripts/firmware.sh` erzeugt die zueinander passenden Dateien. ESP-IDF-Umgebung laden:

```sh
export IDF_TOOLS_PATH="$PWD/.tools/idf-tools"
. .tools/esp-idf/export.sh
cd firmware
idf.py -p PORT flash monitor
```

Die generierten `build/flash_args` und `build/flasher_args.json` sind maßgeblich. Für dieses Layout: Bootloader 0x0, Partitionstabelle 0x8000, OTA-Daten 0x29000, erste App 0x30000. Zweiter OTA-Slot 0x400000, je 0x3d0000 Byte. Keine fremden Bootloader/Partitionstabellen kombinieren.

Ohne WLAN-Konfiguration startet ein WPA2-Setup-AP `Rheinturm-XXXX`, gerätespezifisches Zufallspasswort und Setup-Geheimnis ausschließlich über USB. AP endet nach 15 Minuten. Neu starten, um bei fehlender WLAN-Konfiguration ein neues Setup-Fenster zu öffnen. Im Browser eigenes Admin-Passwort setzen. Kein universelles Standardpasswort.

## Klassischer ESP32 mit 4 MiB

Für einen bestätigten klassischen ESP32 mit 4 MiB und bekanntem LED-Ausgang
die IDF-5.4.2-Werkzeuge für `esp32` installieren. Aus dem Projektstamm in
der IDF-Umgebung ausführen. GPIO und PORT durch die geprüften Werte ersetzen.

```sh
python3 scripts/wifi.py &&
./scripts/firmware.sh esp32 GPIO &&
(cd firmware/build-esp32 && python -m esptool --chip esp32 -p PORT write_flash @flash_args) &&
python3 scripts/wifi.py --port PORT
```

Der Bootloader beginnt bei 0x1000, die Partitionstabelle bei 0x8000,
OTA-Daten bei 0x29000. Apps liegen bei 0x30000 und 0x210000 mit je
0x1e0000 Byte. Nur die zusammengehörigen Dateien aus `build-esp32` verwenden.
Für OTA dasselbe Ziel und denselben GPIO bauen. Der Chip wird geprüft,
die Verdrahtung kann der Controller nicht erkennen. Bei einem Wechsel von
einer fremden Partitionstabelle können bisherige Daten verloren gehen.

## WLAN aus .env

Optional für beide Profile. Im Projektstamm in der ignorierten `.env` je
eine Zeile `NAME=Wert` für `PRIMARY_WIFI_SSID`, `PRIMARY_WIFI_PASS`,
`SECONDARY_WIFI_SSID` und `SECONDARY_WIFI_PASS` hinterlegen. Einfache oder
doppelte äußere Anführungszeichen sind möglich. Keine Shell-Auswertung.
Beide Netze benötigen eine SSID mit 1–32 Bytes und ein Passwort mit 8–63 Bytes
(WPA2 oder höher). In der geladenen IDF-Umgebung aus dem Projektstamm nach
Boardprüfung und Build für den S3 ausführen. Für den klassischen ESP32 gilt die Befehlsfolge oben. PORT jeweils durch die Schnittstelle ersetzen.

```sh
python3 scripts/wifi.py &&
(cd firmware && idf.py -p PORT flash) &&
python3 scripts/wifi.py --port PORT &&
(cd firmware && idf.py -p PORT monitor)
```

Der erste Aufruf validiert nur. Der zweite ersetzt über IDF-Parttool die
Partition `wifi_pair` (4 KiB bei 0x7d0000 auf S3 bzw. 0x3f0000 auf ESP32). Das temporäre Abbild wird danach
entfernt. Die Passwörter liegen im Geräteflash im Klartext. Keine Flash-Abzüge
weitergeben. App, Release und Konfigurationsbackup enthalten diese Daten nicht.
Für ältere Partitionstabellen ist einmalig USB nötig, OTA allein ergänzt die
Partition nicht.

Ein im Webinterface gespeichertes WLAN hat Vorrang. Sonst beginnt der Controller
mit dem Primärnetz und wechselt bei fehlgeschlagenen Verbindungsversuchen
zwischen beiden Netzen. Eine funktionierende Ersatzverbindung bleibt bestehen.
Nach Verbindungsverlust beginnt er wieder beim Primärnetz. Sind beide Netze
unerreichbar, die Daten per USB korrigieren. WLAN- und Werksreset löschen auch
das Netzpaar. Ohne gültige Profile bleibt der Setup-AP verfügbar.

## OTA

Im Systembereich lokales `rheinturm.bin` auswählen und Update bewusst bestätigen. Session, CSRF und Origin/Host werden geprüft. Image wird in den inaktiven Slot gestreamt, Chip/Projekt/Größe und ESP-Imageintegrität geprüft, erst danach wird Bootpartition umgeschaltet. Verbindungsabbruch oder ungültige Daten lassen aktives Image unangetastet. Nach Reconnect Status prüfen; Upload allein beweist keinen gesunden Boot.

Bootloader-Rollback ist aktiv. Nach fünf Sekunden werden Konfiguration, Rendering-Task und LED-Treiberinitialisierung geprüft; WLAN/NTP müssen nicht verfügbar sein. Ein neuer Pending-Slot wird nur bei bestandenem lokalen Check gültig markiert. Bootfehler führen zum vorherigen gültigen Slot. Dieser Ablauf muss real getestet werden. App enthält keine kryptografische Signaturprüfung, ein SHA-256 ist nur Integritätsinformation.

Der API-Pfad `/update/rollback` verlangt Passwortbestätigung und einen nachweislich gültigen vorherigen Rheinturm-v1-Slot. Schema-1-Konfiguration bleibt kompatibel; zukünftige Schemawechsel brauchen explizite Migration und Downgradeprüfung. Kein beliebiges Downgradeversprechen.

## Ohne WLAN

ESP32-S3 über USB anschließen. Gegebenenfalls BOOT gedrückt halten, RESET betätigen, BOOT loslassen (konkretes Boardhandbuch maßgeblich). `idf.py -p PORT app-flash` schreibt nur die App und erhält normalerweise NVS und Partitionstabelle. Bei abweichender Partitionstabelle nur nach Backup den vollständigen passenden Erstflash nutzen.

WLAN-Reset löscht nur WLAN-Zugangsdaten. Factory-Reset löscht Konfiguration und Admin-Credentials sowie WLAN und plant Neustart; Bootloader/App/OTA-Partitionen bleiben erhalten. Systemaktionen verlangen erneute Passwortbestätigung. Wenn Adminzugang vollständig verloren ist, USB-Recovery und gezieltes Löschen der NVS-Partition nutzen, dann Setup erneut durchführen. Vollständiges `idf.py erase-flash` ist eine bewusst destruktive letzte Option und erfordert danach Erstflash. Keine eFuse-, Secure-Boot- oder Flash-Encryption-Aktionen automatisiert.
