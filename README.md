# KASURE

**Physical-Modeling-Synth von trockenmoos** – VST3 (Windows, macOS, Linux), AU und Standalone (macOS).

*Kasure* (掠れ) heißt in der Tuschemalerei der raue, aufgerissene Strich eines fast trockenen
Pinsels: Die Borsten laufen auseinander, das Papier scheint durch. KASURE macht daraus ein
Instrument. Ein modellierter Pinsel – Borsten, Reibung, Faserrauschen – streicht über
modellierte Körper aus Holz, Papier, Metall oder Glas und bringt sie zum Klingen.

Der wichtigste Regler ist die **Nässe**:

- **nass** – die Borsten sind von Tusche gebunden, sie bewegen sich gemeinsam, die Reibung ist
  gleichmäßig: ein satter, tragender, gestrichener Ton.
- **trocken** – die Borsten trennen sich, jede haftet und rutscht für sich, verliert den Kontakt,
  der ganze Pinsel springt über das Papier: brüchig, kratzig, zerfasernd, mit Aussetzern.

Anschlagstärke, Aftertouch und Modulationsrad steuern die Nässe. Mit **Tusche trocknet aus**
wird ein gehaltener Ton langsam trockener, bis der Pinsel nur noch kratzt.

![KASURE](docs/screenshot-kasure.png)

## Funktionen

- polyphon (12 Stimmen), Pitch-Bend, Kanal- und polyphoner Aftertouch, Modulationsrad
- **Pinsel**: Nässe, Borstenzahl (1–24), Druck, Strichgeschwindigkeit, Faserrauschen
- **Resonator**: Modal-Bank (24 Moden) und gestrichene Saite (Waveguide), stufenlos mischbar;
  Material Holz / Papier / Metall / Glas, Dämpfung, Inharmonizität, Strichposition
- **Strich-Hüllkurve** statt ADSR: Ansetzen, Aufdruck, Ziehen, Abheben
- **Tusche trocknet aus** mit einstellbarer Zeit
- Filter (Tief-, Band-, Hochpass), Hall, 23 Presets „by trockenmoos“
- **Strichfeld**: Jeder gespielte Ton malt seinen Pinselstrich live – nass satt und geschlossen,
  trocken in einzelne Borsten aufgerissen
- **Rollbild**: links hängt eine von zehn Tuschezeichnungen von Christoph Campregher;
  jedes Preset zeigt eine andere, ein Klick blättert weiter

Mehr im [Handbuch](docs/HANDBUCH.md).

## Installation

Die fertigen Dateien gibt es unter **Releases** bzw. **Actions → Artifacts** (je ein ZIP für
Windows, macOS und Linux).

| System  | Datei            | Ordner |
|---------|------------------|--------|
| Windows | `KASURE.vst3`    | `C:\Program Files\Common Files\VST3\` |
| macOS   | `KASURE.vst3`    | `~/Library/Audio/Plug-Ins/VST3/` |
| macOS   | `KASURE.component` (AU) | `~/Library/Audio/Plug-Ins/Components/` |
| Linux   | `KASURE.vst3`    | `~/.vst3/` |

**macOS:** Die Plugins sind nicht von Apple beglaubigt. Falls macOS sie blockiert, einmal im
Terminal ausführen:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/KASURE.vst3
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/KASURE.component
```

Gebaut wird auf GitHub Actions: Windows (x64), macOS 26 (Universal: Apple-Chip und Intel),
Linux (x64). Jeder Build lädt den VST3 testweise wie eine DAW und spielt einen Akkord.

## Selbst bauen

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Kasure_VST3
```

JUCE 8.0.15 wird automatisch geladen. Tests: `-DKASURE_BUILD_TESTS=ON`, dann `KasureTests`
(rendert jedes Preset als WAV, Belastungstests, Oberflächen-Schnappschüsse).

## Hinweis zur Entstehung

Konzept, Klangvorstellung, Tuschezeichnungen und alle Tests in Ableton: Christoph Campregher
(trockenmoos). Der gesamte Code wurde von Claude (Anthropic) geschrieben.

---

by trockenmoos · [trockenmoos.com](https://www.trockenmoos.com)

## Licence

KASURE is free software: you can redistribute it and/or modify it under the terms of the **GNU Affero General Public License, version 3**, as published by the Free Software Foundation. See [LICENSE](LICENSE) for the full text.

The plugin is built with [JUCE](https://juce.com), used here under the AGPLv3 arm of its dual licence, together with the Steinberg VST3 SDK that ships with JUCE. Choosing AGPLv3 is what keeps those licences compatible, and it is why the complete source is published here.

It comes with no warranty.
