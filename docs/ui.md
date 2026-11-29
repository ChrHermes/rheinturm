# Oberfläche und eigener SVG-Zwilling

Referenz visuell ausgewertet: `assets/rheinturm-model-reference.png` ist maßgeblich für die Silhouette, `assets/printables-ui-reference.png` ausschließlich für Funktionsideen. Keine fremden Logos, kein Bildhintergrund, keine STL-/CAD-Dateien oder externen Fonts im produktiven UI. Lizenz der Referenzbilder vor öffentlicher Weitergabe klären.

`frontend/src/RheinturmView.svelte` zeichnet die Frontansicht selbst. ViewBox 260×1000; Kronenkorb mit Ring und Streben, rot-weiße Spitze, breiter werdende graue Antenne, zwei auskragende Dachplatten, Restaurantkorb mit 23 Streben und Fenstern, Terrasse, vier mechanische Schaftabschnitte und ausgestellter Fuß. Moderate Metall-/Fensterverläufe statt Fotorealismus. Die Referenz zeigt ähnliche Höhenanteile: Antenne/Restaurant bis knapp 30 %, langer Schaft darunter. Mechanische Schaftfugen sind keine logischen Trennringe.

Geometrie: Mapping-y 0..1 wird auf SVG-Schaft-y 365..925 abgebildet. Fünf Ringbänder folgen ausschließlich dem Mapping, Breite folgt dem konischen Schaft. Mehrpixelringe sind in Teilrechtecke geteilt; Bullaugen nutzen die finalen RGB-Werte, kein aus der Browserzeit abgeleiteter Ersatz. Dunkle LEDs haben keinen Glow. IDs enthalten Sveltes Instanz-ID, logische IDs sind `data-position`-Attribute. Auswahl liefert ID, Rolle und physische Indizes; Tastatur im technischen Modus und zugängliche Liste ergänzen die Grafik.

Design: dunkles Blaugrün, warmes Amber, optional hell/systemabhängig; lokale Systemschrift. Fünf Ansichten, persistenter Zwilling auf Desktop, kompakte Turmansicht vor den Controls mobil. Sichtbarer Fokus, Labels, Alert/Status und Reduced-Motion-CSS. Entwürfe und Livezustand getrennt. UTC-Instant mit Offset für eindeutige DST-Vorschau; keine mehrdeutige lokale Eingabe.

## Visuelle Prüfung

Playwright erzeugt in `artifacts/` Desktop 1440×900 und Mobile 390×844 als Fullpage-PNGs: Live dunkel, Vorschau dunkel/hell und Mapping hell. Tatsächlich betrachtet: Desktop-Vorschau dunkel und Mobile-Vorschau hell. Die Modellteile sind erkennbar, 60 vertikale Punkte, zwei Ringe mit je sieben LEDs und ein Antennenfeuer kommen aus dem API-Mapping (Task 03). Beim hellen Theme wurden nach Sichtprüfung Hover-Kontrast und kurzzeitig kontrastarme Farbtransitionen korrigiert, auf schmalen Displays die Navigation umgebrochen. Dies sind technische Frontansichten, keine CAD-genauen Projektionen. Licht auf dem Bildschirm ist keine photometrische Messung.

| Referenz | Eigene Umsetzung |
|---|---|
| ![Modellreferenz](assets/rheinturm-model-reference.png) | ![Eigene SVG im UI](../artifacts/desktop-preview-dark.png) |

Produktionsassets werden mit Firmware gemeinsam ausgeliefert und gzip-komprimiert. Kein Service Worker, kein CDN. Reconnect setzt Liveframes vollständig neu auf; eine virtuelle Vorschau ist immer separat markiert. Physische Tests werden niemals durch Hover oder Navigation gestartet.

Task-03-UI, Ringdetailauswahl und Vergleichsbilder: [task03.md](task03.md).
