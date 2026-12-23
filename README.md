# CHROMA RACK — Experimental Modular Effects Laboratory

![CHROMA RACK](docs/preview-compact.png)

JUCE / C++20 audio plugin: šest efekt modula u crnom Eurorack kućištu,
patch-bay routing, Motion Designer, modulaciona matrica, scene sa A/B morfom,
preset biblioteka i MIDI Learn.

Isti izvorni kod se builduje za:

| Platforma | Formati | Napomena |
|---|---|---|
| macOS | AU, VST3, Standalone | **Universal Binary** (Apple Silicon + Intel), macOS 10.13+ |
| Windows | VST3, Standalone | x64, statički MSVC runtime (ne treba redistributable) |
| Linux | VST3, LV2, Standalone | |

---

## Build

Potrebno: CMake ≥ 3.22, C++20 kompajler (Xcode 14+, Visual Studio 2022, GCC 11+ / Clang 14+), Git.
JUCE se preuzima automatski (tag `8.0.15`; kod je provjeren i sa JUCE 9.0.7 — `-DCHROMA_JUCE_TAG=9.0.7`). Ako već imaš JUCE, dodaj `-DCHROMA_JUCE_PATH=/putanja/do/JUCE`.

```bash
# macOS (Universal)
cmake -B build -G Xcode
cmake --build build --config Release

# Windows (Developer PowerShell za VS 2022)
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# Linux
sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
                 libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
                 libxrandr-dev libxrender-dev libxi-dev libgl1-mesa-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Gotovi plugini su u `build/ChromaRack_artefacts/Release/` (VST3/, AU/, LV2/, Standalone/).
Instalacija je ručna (`COPY_PLUGIN_AFTER_BUILD` je isključen) — kopiraj `.vst3` / `.component`
u sistemski plugin folder.

---

## Struktura

```
Source/
├── PluginProcessor.*            audio thread, state, timer za MIDI learn i scene
├── PluginEditor.*               1500×1000 platno, skaliranje 50–150 %, raspored sekcija
├── Parameters/
│   ├── ParameterIDs.h           SVI stabilni ID-jevi parametara (jedino mjesto sa stringovima)
│   ├── ParameterLayout.*        opsezi, defaulti, formatiranje vrijednosti
│   └── ModTargets.h             izvori i destinacije modulacione matrice
├── DSP/
│   ├── EffectModule.h           bazna klasa: on/off bez klikova, wet/dry, LED aktivnost
│   ├── Grain / Capture / Loss / Media / Loop / TimeModule.*
│   ├── RoutingEngine.*          Serial / Parallel / Frequency Split / Feedback Matrix
│   └── DspUtils.h               delay, SVF, biquad, allpass, pitch shifter…
├── Modulation/ModulationEngine.* 8 Motion kanala, env follower, random, matrica
├── State/
│   ├── PresetManager.*          factory + user preseti, kategorije, favoriti, import/export
│   ├── FactoryPresets.h
│   ├── SceneManager.*           8 scena, glide, A/B morph
│   └── MidiLearn.*              CC → parametar, lock-free
└── GUI/
    ├── Theme.h                  boje, tipografija, gravirani tekst, šrafovi, brušeni metal
    ├── ChromaLookAndFeel.*      knobovi (crni / krem / brušeni), slideri, meniji, tooltipovi
    ├── ModuleDefinitions.*      deklarativni opis svih šest panela
    ├── Components/              Knob, ToggleSwitch, IlluminatedButton, Led, ChoiceSelector, MeterBridge
    └── Panels/                  TopBar, ModulePanel, RoutingPanel, MotionDesignerPanel,
                                 ModMatrixPanel, MasterPanel, PresetBrowser
```

GUI i DSP su potpuno odvojeni: GUI čita samo `AudioProcessorValueTreeState` i atomske
vrijednosti za prikaz (metri, LED-ovi, faza modulacije, stanje loopera). Ništa iz GUI-ja
ne zaključava audio thread (krive se prenose `SpinLock::ScopedTryLock`-om, MIDI learn preko atomika).

---

## Ubacivanje postojećeg DSP-a

Uključen je kompletan referentni DSP koji radi, da bi plugin odmah svirao. Ako već imaš svoje engine-e:

1. **ID-jevi** — ako se razlikuju od tvojih, promijeni ih samo u `Parameters/ParameterIDs.h`.
   Automatizacija, preseti i MIDI mape idu preko ovih ID-jeva.
2. **Modul** — u odgovarajućoj klasi (npr. `GrainModule::processModule`) pozovi svoj engine.
   Baza već radi on/off crossfade i wet/dry; `processModule` treba da upiše 100 % wet signal.
   Vrijednosti čitaj sa `param.get (mod)` — tako dobijaš i modulaciju iz matrice.
3. **Routing** — `RoutingEngine` poziva module preko `EffectModule::process`, pa ga ne treba mijenjati.

---

## Rad sa interfejsom

| Kontrola | Akcija |
|---|---|
| Knob | prevlačenje / točkić · **Shift** fino · **dupli klik** default · **desni klik** MIDI Learn / Clear / Reset · vrijednost se prikazuje na hover |
| Krem dugme | **tap** = latch · **drži** = momentary (dugme svijetli jače dok je momentary) |
| CAPTURE (modul 02) | ručno hvata fragment i drži ga dok je dugme pritisnuto, nezavisno od praga |
| Metalni toggle | on / off (engine, sync, limiter) |
| Redoslijed pedala | **uhvati modul za zaglavlje i prevuci ga** lijevo / desno — rack s lijeva na desno = tok signala (IN → OUT), strelice na gornjoj šini pokazuju smjer; isto se vidi i mijenja u ROUTING patch-bayu |
| Modul | klik na panel = izbor · **EXPANDED** u gornjoj traci otvara veliki prikaz sa live read-outom i listom modulacija |
| Routing | prevuci čip na čip = zamjena mjesta · prevuci kabl iz OUT džeka na čip = patch odmah iza · dupli klik na čip = engine on/off |
| Motion Designer | oblici: Curve, Sine, Triangle, Ramp, Square, Random, Steps, **Envelope** (jednokratna kriva koju svaka nota ponovo okine, dužina = 1/RATE) · crtanje krive · u STEPS obliku crtaš 16 koraka · **Shift** pomjera krivu · **Alt** četka za glačanje · desni klik = preseti oblika |
| Mod matrica | **ON** prekidač po slotu · SOURCE → DESTINATION · DEPTH traka (krem = +, sea pine = −) · dupli klik na DEPTH = 0 |
| Scene | klik = recall (sa GLIDE) · **Shift+klik** ili STORE → scena = snimi · A / B → scena = strane morfa · MORPH fader |
| Preset | ◀ ▶ listanje · klik na ime = biblioteka · zvjezdica = favorit |

User preseti se čuvaju u:
- macOS: `~/Library/Application Support/CHROMA RACK/Presets`
- Windows: `%APPDATA%\CHROMA RACK\Presets`
- Linux: `~/.config/CHROMA RACK/Presets`

---

## Factory preseti

Init · Dust Cathedral · Endless Haze · Cassette Memory · Broken Codec · Captured Bloom ·
Granular Shimmer · Tape Delay 1978 · Pulse Steps · Film Archive · Split Worlds ·
Feedback Garden · Envelope Codec · Breathing Grains · Capture Pad

---

## Napomene

- Scene ne snimaju performans kontrole (REC/DUB/PLAY loopera, bypass, ulazni/izlazni gain).
- Media modul namjerno kasni samo na efektovanom signalu (oko 14 ms, zbog wow/flutter-a), kao tape pedala; zato se latencija ne prijavljuje DAW-u.
- Dok morph ili glide rade, plugin šalje promjene parametara hostu kao automatizaciju — ako je neki
  od tih parametara istovremeno automatizovan u DAW-u, poslednja promjena pobjeđuje.
- Font: koristi se sistemski sans (Helvetica Neue na macOS-u, Segoe UI na Windowsu). Za identičan
  izgled na svim sistemima ubaci svoj font kao BinaryData i vrati ga iz `theme::font()`.
