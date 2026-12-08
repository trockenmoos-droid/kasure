# KASURE – Handbuch

## Die Idee

Ein Pinsel streicht über einen Körper. Wie er klingt, hängt davon ab, wie viel Tusche er trägt.

Der **Pinsel** besteht aus einzelnen Borsten. Jede Borste reibt am Körper: Sie haftet, baut
Spannung auf, rutscht ab (Stick-Slip), und kann den Kontakt zum Papier verlieren. Ist der Pinsel
**nass**, hält die Tusche die Borsten zusammen – sie bewegen sich wie eine einzige, weiche
Reibfläche. Ist er **trocken**, arbeitet jede Borste für sich: Es kratzt, knistert, reißt ab.

Der **Resonator** ist der Körper, der gestrichen wird: eine Modal-Bank (viele einzelne
Eigenschwingungen, wie bei einer Platte, Schale oder einem Holzstab) und/oder eine gestrichene
Saite (Waveguide mit Reibungsmodell, wie bei einem Bogen).

## Oberfläche

**Rollbild (links)** – eine von zehn Tuschezeichnungen. Jedes Preset hängt ein anderes Bild auf;
ein Klick auf die Rolle blättert weiter. Die Wahl wird mit dem Projekt gespeichert. Beim nassen
Spielen saugt sich das Bild sichtbar mit Tusche voll.

**Strichfeld** – jeder klingende Ton malt seinen Strich: die Höhe entspricht der Tonhöhe, die
Breite dem Druck, die Länge dem Tempo. Nasse Striche sind satt und geschlossen, trockene zerfallen
in einzelne Borsten mit Lücken. Ältere Tusche sinkt langsam ins Papier. Ein Klick wischt das
Blatt sauber.

**NÄSSE** – der große Regler. Sein eigener Pinselstrich wird nass oder trocken, je nach Stellung.
Darunter zeigt „jetzt“ die Nässe, die der Pinsel in diesem Moment wirklich hat (inklusive
Anschlag, Aftertouch, Modrad und Austrocknen).

## Regler

### Pinsel
| Regler | Wirkung |
|---|---|
| Nässe | Grundnässe des Pinsels: trocken (brüchig, kratzig) bis nass (satt, tragend) |
| Borsten | 1–24 Borsten. Wenige: einzelne Kratzer und Klicks. Viele: dichter, rauschender Strich |
| Druck | Wie fest der Pinsel aufliegt; mehr Druck = kräftiger, voller, bei der Saite „kehliger“ |
| Tempo | Strichgeschwindigkeit: langsam = dunkel und ruhig, schnell = hell, mehr Reibung |
| Faser | Faserrauschen: Papierfasern, an denen trockene Borsten hängen bleiben |

### Strich (statt ADSR)
| Regler | Wirkung |
|---|---|
| Ansetzen | Zeit, bis der Pinsel voll aufliegt |
| Aufdruck | kurzer Extra-Druck beim Aufsetzen – der Klecks am Strichanfang |
| Ziehen | Druckverlauf, solange die Taste gehalten wird: links nachlassend, rechts zunehmend |
| Abheben | wie langsam der Pinsel nach dem Loslassen abhebt. Beim Abheben wird der Strich trockener – wie beim echten Pinsel, dessen Strichende aufreißt |
| TUSCHE TROCKNET AUS | ein gehaltener Ton wird langsam trockener |
| Austrocknen | Zeit bis zum fast trockenen Pinsel (0,5–30 s) |

Nach dem Abheben klingt der Körper von selbst aus – wie lange, bestimmen Material und Dämpfung.

### Resonator
| Regler | Wirkung |
|---|---|
| Material | **Holz** (Stab mit Körper, warm, kurz) · **Papier** (gespannte Membran, stark gedämpft, rauschend) · **Metall** (steife Saite / Draht, lang, singend) · **Glas** (Schale, wenige Teiltöne, jeder schwebend gedoppelt) |
| Saite | links nur Modal-Bank, rechts nur gestrichene Saite, dazwischen beide |
| Dämpfung | wie schnell der Körper ausklingt |
| Inharm. | Steifigkeit und Unregelmäßigkeit: Teiltöne werden gestreckt und verstimmt |
| Position | wo der Pinsel berührt: am Rand dünn und obertonreich, zur Mitte hin voll |

### Spiel
| Regler | Wirkung |
|---|---|
| Anschlag | wie stark die Anschlagstärke die Nässe verändert (fester = nasser) |
| Aftertouch | wie stark Aftertouch die Nässe verändert (Kanal- und polyphoner Aftertouch); links umgekehrt (drücken = trockener) |
| Modrad | wie stark das Modulationsrad die Nässe verändert; links umgekehrt |
| Bend | Pitch-Bend-Bereich in Halbtönen |

Aftertouch erhöht zusätzlich den Druck.

### Klang
Filter (Tiefpass, Bandpass, Hochpass) mit Cutoff und Resonanz, Hall mit Raumgröße,
Lautstärke. Am Ausgang sitzt eine sanfte Sättigung als Übersteuerungsschutz.

## Spieltipps

- **Nässe auf null, Modrad auf voll:** Mit dem Rad malst du von trocken nach nass und zurück.
- **Gleiche Taste nochmal:** Der Pinsel setzt auf denselben, noch klingenden Körper –
  wie ein zweiter Strich über dieselbe Stelle.
- **Papier + viele Borsten + Faser hoch:** Rascheln, Wind, Reisig.
- **Glas + Saite + nass:** singende Glasränder; mit trockenem Pinsel werden daraus Eisblumen.
- **Tusche trocknet aus** mit langen Tönen: Jede gehaltene Note erzählt ihren eigenen
  Strich, vom satten Ansatz bis zum zerfaserten Ende.

## Presets

Erste Striche · Holz · Papier · Metall · Glas · Trocknend – 23 Presets „by trockenmoos“.

## Eigene Scans

Siehe `assets/README.md`: Zeichnungen in `assets/scans/`, ein Papier-Scan als `assets/ui/paper.jpg`.

---

Konzept und Tuschezeichnungen: Christoph Campregher (trockenmoos) · Code: Claude (Anthropic)
