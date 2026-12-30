# Word clock (Wortuhr)

A screensaver for [Tessera](https://github.com/MaxGramser/homeassistant_espscreen) screens: the time in words on a grid
of letters, on black.

| German | English |
|---|---|
| ![German: ES IST FÜNF VOR ZWÖLF, four minute points, SONNE](images/german.png) | ![English: IT IS FIVE TO TWELVE, four minute points, SUN](images/english.png) |

*Simulator renders (Tessera plugin bench, 480 x 480), time fixed at 11:59, with surplus.*

- **German or English**, chosen in the step's options.
- German quarters two ways: *viertel zehn / dreiviertel zehn* (southern) or *viertel nach / viertel vor*.
- Five-minute steps in words, the minutes in between as **four corner points**.
- Seven colours, built from the screen's theme. Dimmed while the night levels hold.
- An extra word, **SONNE / SUN**, lights while there is solar surplus (optional).

It stays within the rules of the plugin API: no timer and no animation of its own, only `on_tick` once a second, and
only the letters that changed are drawn again.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. Open the screen's **Settings** and the **Screensaver** card. Turn on **Show in standby** (and **Auto standby**).
3. Put **Word clock** into the order of steps. It asks for an entity:
   - a sensor with the surplus in **W or kW** (for example your grid export), or a `binary_sensor` / `input_boolean`
     that is on during surplus;
   - or `sun.sun` if you do not want the sun word.
4. Choose language, quarters, colour, the surplus limit (default 500 W) and night dimming in the same drawer.

The sun word lights from the limit on and goes out below 80 % of it, so it does not flicker.

## Test

`python3 test/test_times.py` reads the lit letters for every minute of the day in all three variants and compares them
with the expected sentences (needs a C++17 compiler).

## Tested on

**On a real screen:** Guition ESP32-S3-4848S040 (480 x 480) only, with version 0.1.0.

**Simulated only** (the Tessera plugin bench, `tools/preview.py --all`, German and English, lit sun word and all four
points): 54 screen layouts from 240 x 320 up to 1280 x 800, lying down and standing up, showed no clipped or overlapping
letters. On large 7 to 10 inch screens the letters are small for the grid, as the screen's text fonts stop there.

Not covered: the Waveshare 4.3, 5 and 7 inch never go into standby, so no screensaver shows on them. The bench could not
build or photograph the Tab5, Waveshare 4 v4, reTerminal E1001 and reTerminal Sticky.

![The word clock simulated on different screen sizes, each labelled with pixels, inches and board](images/sizes.png)

*One example per pixel size and font, German and English mixed. Simulator, not photos.*

## Maintenance

**No warranty, no regular updates.** Best effort, as is. This is a hobby plugin made for one home. Issues are welcome, but I do not promise fixes or updates
for new Tessera releases. A fork is just as welcome.

## Auf Deutsch (kurz)

Die Uhrzeit in Worten als Bildschirmschoner: deutsch oder englisch, "viertel zehn / dreiviertel zehn" oder "viertel
nach / viertel vor", Fünf-Minuten-Schritte plus vier Eckpunkte für die Minuten dazwischen, sieben Farben, nachts
gedimmt. **SONNE / SUN** leuchtet bei PV-Überschuss: Als Entität der Stufe einen Sensor in W oder kW wählen (z. B. die
Netzeinspeisung) oder einen Schalter, der bei Überschuss an ist; mit `sun.sun` bleibt das Wort aus. Grenze
einstellbar (Vorgabe 500 W, aus unter 80 % davon).

**Pflege:** Keine Gewährleistung und keine regelmäßigen Updates; alles ohne Gewähr, nach bestem Wissen. Ein Hobby-Plugin für ein Zuhause. Issues sind willkommen, aber Fixes oder
Updates für neue Tessera-Versionen sind nicht zugesagt. Forks sind willkommen.

MIT licence.
