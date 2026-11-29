# Task 03 – UI und physisches LED-Modell

Release Candidate, keine physische Abnahme und kein Flash. Standard: 75 diffuse 5-mm-PL9823, eine serielle Datenkette, parallele 5-V-Versorgung. PL9823-RMT/DMA-Ausgabe mit 350/1350-ns-Pulsen, MSB zuerst, 200 µs Low-Latch und vorläufiger RGB-Farbfolge; siehe [Hardwaredetails und Timingquelle](hardware.md). Board/GPIO/Farbreihenfolge, elektrische Datenreihenfolge und Montagepositionen sind weiterhin zu prüfen.

Von oben: Antennenfeuer (1), Stunden (18 = 11 Uhr + 7 Reserve), oberer Ring (7), Minuten (15 = 14 Uhr + 1 Reserve), unterer Ring (7), Sekunden (27 = 14 Uhr + 13 Reserve). Insgesamt 39 Zeitleuchten, 21 Reserven, 14 Ring-LEDs und ein Antennenfeuer. Techniketage und Restaurant bleiben unbeleuchtet. Zusätzliche `auxiliary`-Positionen ermöglichen spätere Erweiterungen.

## Zuordnung und Steuerung

Mapping-Schema 2 kennzeichnet die vorläufige Montagezuordnung mit `provisional: true`. Die Referenz zählt elektrisch von oben nach unten: Antenne 0, Stunden 1–18, oberer Ring 19–25, Minuten 26–40, unterer Ring 41–47, Sekunden 48–74. Innerhalb der vertikalen Gruppen folgen vorläufig erst Zehner, dann Einer und danach Reserve; dies ist keine Montagevorgabe. Ring-Indizes: zuerst frontal, danach sechs umlaufend. IDs/Geometrie, elektrische Indizes und Uhrfunktion bleiben getrennt. Doppelte IDs, Indizes, Ränge und ungültige Bereiche werden abgelehnt. Schema 2 fordert vollständige Adressabdeckung und die exakten physischen Gruppengrößen; spätere Zusatzleuchten müssen eigene Zuordnungen erhalten.

Reservelichter bleiben schwarz, solange keine explizite Farbe/Funktion im Mapping bzw. Diagnose aktiv ist. Beide Ringe und das Antennenfeuer haben eigene Farbe, Aktivierung und Helligkeit (Standard Rot, 25 %); Bedienelemente unter Beleuchtung. Solche Ausgabeänderungen entziehen keine Hardwarefreigabe. Änderungen der Zuordnung oder elektrischer Parameter tun dies weiterhin. Automatik/Profilabschaltung und insbesondere global Aus gelten für sämtliche LEDs; global Aus hat auch vor Diagnose Vorrang.

## Kompatibilität

Config- und Backup-Hüllschema bleiben 1; das eingebettete Mapping erhält Version 2. Die bestehenden JSON-Schemadateien akzeptieren beide Mappingversionen und die additiven Steuerfelder. Gemeinsame C++-Migration validiert zuerst den Altstand und ersetzt ausschließlich das exakt unveränderte frühere 44-LED-Referenzmapping durch die 75-LED-Referenz, mit entzogener Hardwarefreigabe. Profile, Revision und übrige Einstellungen bleiben erhalten. Auch der migrierte Stand wird vollständig validiert. Ein für 75 LEDs bereits im Ruhestrom unzureichendes Altbudget wird abgewiesen und niemals automatisch angehoben; beim Start greift die bestehende Wiederherstellung bzw. sichere Standardkonfiguration, die Originalgeneration bleibt erhalten. Migration läuft beim Laden beider Firmware-NVS-Generationen, im Simulator, bei Anwendung und beim Restore-Dry-Run. Erst ein erfolgreicher Speichervorgang schreibt den migrierten Stand; Originaldateien werden beim Laden nicht überschrieben.

Individuell veränderte Alt-Mappings bleiben unverändert als Schema 1 lesbar und erhalten in der UI einen Altbestand-Hinweis. Für den neuen Aufbau bewusst das Referenzmapping laden, elektrische Zuordnung prüfen, validieren und speichern. Unbekannte Versionen werden abgewiesen. Ein Downgrade auf Software ohne Mapping-2-Unterstützung ist kein zugesicherter Wiederherstellungsweg. `config.legacy.json` hält die alte Referenz für Migrationstests fest; Backups enthalten weiterhin keine Zugangsdaten.

## Oberfläche und Zwilling

Kompakter gemeinsamer Header mit Tabs, Darstellungsauswahl und getrennt erkennbarem Simulator-/Hardwarestatus. Branding, Breadcrumbs, Eyebrows und Marketingtexte entfernt. Neutraler Panelhintergrund, bestehende Palette und Themes. Effektfelder erscheinen nur für den gewählten Effekt. Sachliche deutsche Beschriftungen und Statusübersetzungen.

Die bestehende SVG-Silhouette bleibt erhalten. 60 einzelne Schaftpunkte, zwei Ringbänder mit je sieben aus dem Framebuffer gespeisten Segmenten und ein Antennenfeuer; mechanische Fugen bleiben dunkel. Diagnose und Mapping teilen denselben Zwilling. Die technische Ringliste erschließt alle sieben Indizes einzeln, einschließlich Rückseite. Nach Änderungen am Mapping wird kein Frame mit veralteter Zuordnung auf den Entwurf projiziert; die Core-Vorschau berechnet ihn neu.

## Vergleichsbilder

Vorher: bestehende Task-02-Aufnahmen unter `assets/task02/after-{desktop,mobile}-{light,dark}.png`, Git-Ausgangspunkt `39faeba`. Nachher: `assets/task03/after-{desktop,mobile}-{light,dark}.png`. Angehaltene Vorschau 12:34:56 UTC, Desktop 1440×1000 und Mobile 390×844. Die alten Bilder dokumentieren den damaligen 44-LED-Aufbau; der neue Aufbau hat die oben beschriebenen zusätzlichen physischen LEDs und rote Ringe. Deshalb kein photometrischer Vergleich.
