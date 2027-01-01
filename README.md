# Kennzeichensammler für Pebble Time 2 und Pebble Round 2

Kürzel mit dem Finger auf die Uhr zeichnen, merken und später am Handy von Hand in den Kennzeichensammler übertragen. Sammeln geht ganz ohne Handy.

## Bedienung

| Knopf | Beim Zeichnen und Tippen | In der Liste |
|---|---|---|
| Oben | anderer Vorschlag für das letzte Zeichen; bei der Tastatur ABC/123 | hoch |
| Oben lang | Land eingeben (D oder DE, A, PL …) | |
| Mitte | speichern / Land übernehmen | abhaken |
| Mitte lang | eingegebenes Land als Standard merken | Eintrag löschen |
| Unten | wechselt zwischen Standardland und den letzten drei eingegebenen Ländern | runter |
| Unten lang | Liste öffnen | |
| Zurück | letztes Zeichen löschen, sonst beenden | zurück |

Nach jedem Zeichen kurz warten (0,65 Sekunden), dann erscheint es oben und wird vorgelesen (an/aus in den Einstellungen am Handy). Ein gewähltes Land bleibt, auch nach einem Neustart. Zurück zum Standardland: mit Unten durchwechseln, oder blaues Feld antippen und gleich OK. Ein schon eingegebenes Kürzel bleibt beim Wechseln stehen, wenn es im neuen Land möglich ist. Wer direkt nach der Länderwahl ohne Kürzel speichert, merkt sich nur das Land. Platz ist für 150 Einträge.

Die Pebble Round 2 hat keinen Lautsprecher: Dort wird nichts vorgelesen, sonst ist alles gleich.

## Einstellungen am Handy

In der Pebble-App das Zahnrad beim Kennzeichensammler antippen. Dort steht die ganze Liste zum Abhaken und Löschen, dazu Standardland, Eingabe, Vorlesen und die Tastenbelegung. Erst „Speichern“ schickt Änderungen an die Uhr. Die Seite steckt in der App und braucht kein Internet.

## Kreis und Bundesland

Bei deutschen Kürzeln zeigt die Uhr Kreis oder Stadt und das Bundesland, auch in der Liste. Die 789 Kürzel stehen in `werkzeug/kennzeichen-de.tsv` (dort ändern, dann `python3 werkzeug/orte.py` und neu bauen). Unbekannte Kürzel lassen sich trotzdem speichern. Quellen: Wikipedia, „Liste der Kfz-Kennzeichen in Deutschland“ (CC BY-SA), ergänzt nach dem KBA-Faltblatt vom 16.04.2026.

## Schilder je Land

Das Kennzeichen oben sieht aus wie im gewählten Land: Niederlande gelb, Österreich mit roten Streifen, Schweiz mit Wappen und ohne Blau, Belgien mit roter Schrift und so weiter. Neue Länder oder Änderungen: Tabelle `SCHILDER` in `src/c/main.c`.

## Tastatur

Ein Tipp auf das blaue Landesfeld öffnet die Länderwahl (nochmal tippen bricht ab), wie Oben lang. Ein Tipp auf den Rest des Kennzeichens wechselt zwischen Zeichnen und Tastatur (die Wahl bleibt gemerkt). Erst auf eine Gruppe tippen (ABC), dann auf den Buchstaben. Ziffern gehen direkt. Schwarze Felder führen zu keinem echten deutschen Kürzel, gehen aber trotzdem. Felder mit dunkler Schrift gehen beim gewählten Land gerade nicht.

## Aufbau

| Datei | Aufgabe |
|---|---|
| `src/c/main.c` | Zeichnen, Knöpfe, Länder, Liste, Speicher |
| `src/c/erkennung.c` | Zeichen erkennen; Vorlagen stehen oben in der Datei |
| `src/c/orte.c` | Kreis und Bundesland nachschlagen |
| `src/c/stimme.c` | Aufnahmen abspielen |
| `src/pkjs/index.js` | Handy: Austausch mit der Uhr (Aufbau der Nachrichten steht oben) |
| `src/pkjs/einstellungen.js` | Handy: Einstellungsseite |
| `test/handy-test.js` | Test des Handy-Teils: `node test/handy-test.js` |
| `werkzeug/stimme.py` | erzeugt `resources/stimme.bin` und `src/c/stimme_daten.h` neu |
| `werkzeug/symbol.py` | zeichnet das Symbol im Uhrenmenü |
| `test/finger.py` | bedient die App im Emulator (zeichnen, tippen, Knöpfe, Bilder); mit `UHR=gabbro` davor auf der Round 2 |
| `test/erkennung-test.c` | Test der Erkennung am Rechner (Aufruf steht oben in der Datei) |

Maße je Uhr stehen oben in `src/c/main.c`. Bauen: `pebble build` (eine Datei für beide Uhren). Auf die Uhr: `pebble install --phone <Adresse des Handys>`.

Stimme: Thorsten-Voice (CC0), erzeugt mit Piper.
