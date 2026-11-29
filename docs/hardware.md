# Hardware und Inbetriebnahme

Vorläufiger Vertrag: generisches ESP32-S3-DevKit mit **8 MiB Flash**, keine PSRAM-Pflicht. GPIO **48** ausschließlich als Entwicklungsannahme in `firmware/board_profiles/reference.hpp`; bei endgültigem Board gegen Schaltplan prüfen (Onboard-RGB-LED, Boot-/Flash-/USB-/PSRAM-Pins und weitere Belegungen berücksichtigen). UI bietet keine freie GPIO-Eingabe. Finale Boardvariante, LED-Modell, RGB-/GRB-Reihenfolge, Anzahl und Mechanik bleiben offen.

Datenkette ESP → AHCT-Pegelwandler (z. B. 74AHCT125, korrekt beschaltet) → etwa 220–470 Ω Serienwiderstand nahe Sender → DIN → DOUT/DIN der nächsten LED. Alle Massen gemeinsam. Versorgung der LEDs **parallel**, niemals durch Datenpins. Ausreichend dimensioniertes 5-V-Netzteil, Sicherungen passend zu Leitungen/Strängen, Abblockkondensatoren je Segment und geeigneter Pufferkondensator an Einspeisung. Zusätzliche Einspeisepunkte anhand Leitungslänge, Last und gemessenem Spannungsabfall wählen. Keine Zusicherung einer störungsfreien Verdrahtung ohne Messung. Keine Mischung von RGBW-/anderen Protokollen mit WS2812-RGB voraussetzen.

Defaultbudget 500 mA, angenommen 1 mA Ruhe pro LED und 20 mA je voll aktivem Kanal, Tag 35 %, Nacht 8 %, Gamma 2,2. **Nur Schätzmodell**, kein Netzteilschutz. Bereits schwarzer Frame benötigt Ruhestrom. Ist dieser höher als das Budget, wird die Konfiguration abgelehnt. 256 LEDs sind die Validierungsobergrenze, nicht eine gemessene Leistungsfreigabe. Unbestätigt keine normale Beleuchtung, nur Einzeltest mit 8 % Farbwert und zusätzlich höchstens 100-mA-Schätzbudget. Weißtest ausschließlich bewusst begrenzt.

## Reihenfolge

1. Board/Flash/GPIO nach Datenblatt prüfen, Versorgung noch getrennt.
2. LED-Protokoll und Farbfolge bestätigen, Masse/Pegelwandler/Datenführung prüfen.
3. Versorgung mit Messgerät, Strombegrenzung und Sicherung in Betrieb nehmen; Budget konfigurieren.
4. Einzel-LED-Locator verwenden, RGB-Kanäle und DOUT-Richtung prüfen.
5. Mapping im Editor anpassen: logische Position, Rank, physischer Index bzw. Ring-Indizes, normalisierte Geometrie.
6. Segment-/Ringtests, Zeit-Test, Off, ungültige Zeit und Stromlimit prüfen.
7. Erst nach Prüfung das Hardwareprofil bestätigen und speichern. Mapping/elektrische Änderungen erfordern erneute Bestätigung.
8. Dauerlauf, Versorgungserwärmung, Spannungsabfall und Signalform unter WLAN-/UI-Last messen.

`hardware/led-mapping.example.json` beschreibt 44 virtuelle LEDs. Fixtures unter `shared/fixtures` ergänzen umgekehrte Kette, Mehrpixelringe und unbelegte LEDs. Mechanische Fugen sind unabhängig von den fünf logischen Ringen. Keine Millimetermaße aus der Referenzzeichnung ableiten.
