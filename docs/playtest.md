# Playtests, Bug-Reports und automatische Tests

Wie in RA2 PPC und Siedler 4 PPC gibt es drei Ebenen:

| Ebene | Wer | Wo | Wofür |
|---|---|---|---|
| **Playtest** | du, von Hand | PowerBook G3 oder QEMU-VM (Mac OS 9.2.2, G3), `tools/playtest.sh` | Spielt es sich wie das Original? Findet Bugs, die kein Skript findet |
| **Regression** | Claude, automatisch | Linux-Host-Build, `tools/regress.sh` | Bleibt alles, was schon ging, nach jeder Änderung gleich? |
| **Abnahme** | Claude, automatisch | PowerBook G3 über macdbg (`tools/machw.py autotest`) | Ein Feature gilt erst als fertig, wenn es dort wie das Windows-Original (winref) läuft |

Jeder Bug aus einem Playtest wird zu einem automatischen Test, damit er
nicht wiederkommt.

## 1. Playtest

```bash
tools/playtest.sh
```

Das baut den aktuellen Stand (`retro68/build-german-debug`), kopiert ihn in
das Playtest-Image der QEMU-VM und bootet Mac OS 9. Mit
`record_input=1` (setzt das Skript in `options.cfg`) schreibt das Spiel
jede Eingabe als abspielbares Autotest-Skript nach `JA2INPUT.txt`.

- `tools/playtest.sh shot <name>`: Screenshot der VM nach
  `.playtest/<session>/shots/`.
- Nach dem Ende liegen Log, `JA2INPUT.txt`, `Ja2.set`, Spielstände (ab
  Phase 6) und Screenshots in `.playtest/<datum>-<commit>/` (git-ignoriert).
- Auf dem PowerBook: die App aus dem JA2-Ordner starten; Log und
  `JA2INPUT.txt` holt Claude danach mit macdbg.

QEMU sagt nichts über das Tempo, Zahlen nur vom PowerBook. Rechtsklick:
rechte Maustaste oder Ctrl+Klick.

## 2. Bugs melden

```bash
tools/playtest.sh report            # zur letzten Session
tools/playtest.sh report <session>  # zu einer älteren (tools/playtest.sh list)
```

Öffnet eine Vorlage im Editor und legt nach einer Rückfrage ein
**GitHub-Issue** in `bertibertig/ja2-ppc` an (Labels `playtest`, `bug`).
Ohne Skript: *New issue > Playtest-Bug* auf GitHub, gleiche Felder.

- Ein Bug pro Issue; der Titel sagt, *was* *wo* falsch ist.
- Erwartung: wie im Windows-Original.
- Schwere: 1 Absturz/Hänger, 2 Spiel falsch, 3 Grafik/Ton/Text,
  4 Bedienung/Tempo.
- Vorher „Bekannt, nicht melden“ unten ansehen.

## 3. Was Claude mit einem Issue macht

1. Issue und Session lesen (Log, Eingaben, Screenshots).
2. Nachspielen: `tools/playtest.sh replay <id>` spielt `JA2INPUT.txt` auf
   dem Host-Build ab (mit dem `seed`, wo Zufall eine Rolle spielt).
3. Mit dem Original vergleichen (`winref`, `compare_screens.py`): ein Bug
   ist nur einer, wenn der Port vom Original abweicht.
4. Test anlegen: `tests/autotest/bugs/issue-<N>.txt` mit einem Fall in
   `tests/regress.txt`, der fehlschlägt, solange der Bug da ist.
5. Fixen (Original zuerst lesen), Regression grün, PowerBook.
6. Issue mit dem Commit schließen (`Fixes #N`) und einen Punkt in die
   Prüfliste unten.

## 4. Automatische Tests

```bash
tools/regress.sh          # alle Fälle aus tests/regress.txt auf dem Host
tools/regress.sh phase3-laptop
```

Ergebnis pro Fall in `.regress/<name>/`, Zusammenfassung
`.regress/summary.txt`; Exit-Code 0 nur, wenn nichts fehlschlägt. Vor
jedem Milestone laufen dieselben Skripte auf dem PowerBook
(`tools/machw.py autotest`) und werden mit winref verglichen.

## 5. Bekannt, nicht melden

Stand 2026-11-29, Details in `docs/todo.md`:

- Nur Menüs, Intro und Laptop. Taktik, Strategiekarte und Spielstände
  fehlen (Phasen 4–6); Bildschirme ohne Port zeigen einen Hinweis und
  gehen zurück ins Hauptmenü.
- Ein angeheuerter Söldner kommt nicht an; die Zeit im Laptop läuft noch
  nicht stündlich weiter (m3.5).
- Läuft im Fenster 640x480; Vollbild nur mit `display_mode=switch`
  (noch nicht auf dem PowerBook geprüft).
- Fehlermeldungen des Spiels (`MessageBox`) stehen nur im Log.

## 6. Playtest-Prüfliste

Was beim nächsten Anspielen geprüft werden soll. Pro Änderung ein Punkt
(prüfbar, mit Commit oder „bc7d121“). Abhaken, wenn es auf
dem PowerBook (oder in der VM) wie erwartet war; sonst Issue. Rückwirkend
aus Git-Verlauf und Milestones angelegt am 2026-11-29; die automatischen
Läufe vom 2026-10-28/29 ersetzen das Anspielen von Hand nicht.

### Start, Intro und Menüs

- [ ] Intro-Filme (m1.1, ee8f709): nach „Neues Spiel“ und Schwierigkeit
      laufen die Filme flüssig mit Ton, ohne Farbfehler oder Blöcke;
      Escape überspringt; Log `Video: stats … audio_dropped=0`.
- [ ] Hauptmenü (m2.1, 3b94273): Splash, dann das Menü mit deutschen
      Texten; Buttons leuchten beim Überfahren; Menümusik läuft; Klicks
      klingen sauber, nicht nach Rauschen (2eac6b7).
- [ ] Optionen und Spieleinstellungen (m2.1, f119ec2): Regler und
      Häkchen bewegen sich, Werte bleiben nach Verlassen und Neustart
      (`Ja2.set`); Mitwirkende scrollen.
- [ ] Start bis Hauptmenü in etwa 7,5 s (cc794fb, eigener Lesepuffer).

### Laptop

- [ ] Laptop öffnen (m3.1, 30423ab): Fenster-Animation in etwa 0,2 s
      (76d2502), E-Mail von Enrico, Hilfe, Web, Dateien, Logbuch,
      Personal, Finanzen; Bilder wie unter Windows.
- [ ] AIM anheuern (m3.2, 4d9ab7c): Gus' Seite, Videokonferenz mit
      Sprache und Lippen synchron (793932d), Vertrag 1 Tag, Geld wird
      abgezogen, Gus steht im Personal „unterwegs“.
- [ ] Seiten (m3.3, 6a6d291): Links, Bobby Ray („In Arbeit“), Bestatter,
      Blumen (Galerie, Bestellung), Versicherung, MERC; IMP-Fragebogen bis
      zum Ende; Tage später Specks und die BSE-Mail.

- [ ] Gus für eine Woche ohne Ausrüstung anheuern ($42.900), dann bei
      „Hammer, Amboß und Steigbügel“ versichern (m3.5, d8ed051): Beitrag $360, Gus „ist versichert“, Logbuch-Eintrag.
      Zeit vergeht im Laptop nicht (wie unter Windows); Ankunft, Specks
      Mail und M.E.R.C. lassen sich bis zur Kartenansicht (Phase 5) nur
      per Skript prüfen: `tools/machw.py autotest
      tests/autotest/phase3-time.txt`.

- [ ] IMP von Hand (m3.6, 51ded46): Psych-Pro-Mail, Code
      XEP624 auf der BSE-Seite, Formular, Fragebogen, Eigenschaften,
      Porträt, Stimme, $3.000 bezahlen; der neue Söldner steht im
      Personal. Fähigkeiten sind Zufall (auch unter Windows).

### Taktik (Phase 4: 8b4e5f4, 4de4518)

Automatisch geprüft auf QEMU, dem Linux-Host und seit 2026-12-02 auch auf
dem PowerBook (`phase4-omerta`, `phase4-landing`, `phase4-combat` bestehen,
noch nicht committet). Von Hand ist alles noch offen.

- [ ] Scrollen in Omerta (Pfeiltasten und Mausrand) auf dem PowerBook:
      fühlt es sich flüssig genug an? Gemessen 19 ms im Mittel, Spitzen
      um 40 ms (`phase4-profile`, noch nicht committet).
- [ ] Ton beim Kampf auf dem PowerBook anhören: Schüsse, Treffer,
      Hubschrauber, Vögel/Wind, Gus' Sprüche.

- [ ] Nach dem Anheuern den Laptop verlassen: Kartenbildschirm, dann
      Zeitraffer (Leertaste) startet den Hubschrauberflug nach Omerta (A9);
      Ladebalken, dann die Karte von Omerta mit der Taktik-Hilfe wie unter
      Windows (m4.1; auf QEMU 100 % gleich).
- [ ] Omerta: Boden, Häuser, Bäume, Dächer und Schatten an der richtigen
      Stelle; beim Scrollen keine Streifen oder falschen Kacheln (Z-Buffer-
      Blitter, renderworld.c, Byte-Order der Kartendatei).
- [ ] Hubschrauber mit Schatten fliegt ein, Gus seilt sich ab, sagt „Ich
      nehme Feinde wahr“; Porträt, Waffe und Team-Leiste unten (m4.2).
- [ ] Söldner hinter Wänden erscheinen als Umriss/Raster (Obscured-
      Blitter), Schatten und halbdurchsichtige Objekte stimmen,
      Umriss unter dem Mauszeiger (m4.2).
- [ ] „UNTERBRECHUNG!“: der rundenbasierte Kampf beginnt, der Gegner auf
      dem Dach schießt mit Leuchtspur (m4.2/m4.4).
- [ ] Laufen im Rundenmodus: erster Klick zeigt Weg und AP-Kosten, zweiter
      Klick läuft; Türen öffnen, Gegenstände aufheben und ablegen, Licht und
      Nacht, Umgebungsgeräusche (m4.3).
- [ ] Schießen: erster Klick auf den Gegner zielt, zweiter schießt; AP und
      Munition sinken, Treffer mit Blut und Schusston, ein Gegner fällt
      (m4.4).
- [ ] Taste D beendet den Zug; „SPIELZUG GEGNER“, die KI bewegt sich und
      schießt zurück, bei 3 gegen 1 fragt sie einmal „Ergeben?“ (Nein
      wählen); danach wieder „SPIELZUG SPIELER“ (m4.4).
- [ ] Klick aufs Porträt: Inventar von Gus mit seinen Gegenständen.
- [ ] Übersichtskarte (Radar unten rechts) und die halbe Kartenansicht
      (Taste Einfg/„overhead map“, `HalfRect`-Blitter).

### Plattform (m3.4, bc7d121)

- [ ] Start bis Hauptmenü in etwa 7 s; während des Ladens reagiert der
      Finder (Fenster lässt sich bewegen), kein Hänger mit virtuellem
      Speicher an.
- [ ] Laptop: Seitenwechsel und Fenster-Animation flüssig, keine Streifen
      oder Farbfehler im Fenster (neue CopyBits-Ausgabe); nach Verdecken
      durch ein anderes Fenster wird das Bild wieder vollständig.
- [ ] Intro-Filme weiter flüssig mit Ton (14,9 fps).
- [ ] Optional `display_mode=switch` in `options.cfg`: Vollbild 640x480
      ohne Menüleiste, nach dem Beenden wieder die alte Auflösung.
      Automatisch geprüft am 2026-11-29 (m3.5, d8ed051); von Hand noch offen.
- [ ] Während das Spiel läuft, antwortet macdbg (z. B. `screenshot`).

### Test-Werkzeuge (m3.4, bc7d121)

- [ ] `tools/os9-emu.sh agent-start`, dann `tools/machw.py --target
      qemu-os9 autotest tests/autotest/phase2-menus.txt`: `result=pass`.
- [ ] `tools/regress.sh --emu`: Host- und VM-Fälle grün.
- [ ] `tools/winref.sh run tests/autotest/phase2-menus.txt`: Bilder in
      `.winref-out/phase2-menus/`.

### Playtest-Werkzeuge

- [ ] `tools/playtest.sh` (bc7d121): baut, startet die VM,
      `shot` legt ein Bild in die Session, nach dem Beenden liegen Log,
      `JA2INPUT.txt` und `Ja2.set` in `.playtest/<session>/`; `report`
      fragt vor dem Anlegen des Issues; `replay` spielt die Aufnahme auf
      dem Host ab und endet mit `result=pass`.
