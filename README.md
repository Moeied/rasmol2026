# RasMol 2026 – Modern SDL2 & 64-Bit Edition

En modernisert, kryssplattform 3D-molekyl-, atom- og kjernevisualiserer bygget på den klassiske **RasMol v2.6b2**-motoren – utvidet med ekte 32-bits SDL2-grafikk, 64-bits indeksering for gigantiske biomolekyler (>1 million atomer), moderne mmCIF-støtte, anaglyf 3D-brillemodus, direkte nedlasting fra RCSB PDB samt interaktiv avstands-, vinkel-, atom- og kjerneinspeksjon.

---

## 1. Bakgrunn og originalt opphav

* **Originalt program:** RasMol v2.6b2 (August 1995)
* **Opprinnelig forfatter:** Roger Sayle (Biomolecular Structures Group, Glaxo Research and Development, Greenford, Middlesex, Storbritannia)
* **Historisk betydning:** RasMol var et pionerprogram innen strukturell bioinformatikk og kjemi på 1990-tallet, kjent for sin lynraske programvarebaserte 3D-rendering av proteiner, DNA og små molekyler uten krav til dyr 3D-maskinvare.

Den originale Unix/Linux-utgaven var skrevet for eldre X11 (`Xlib`), 8-bits fargepaletter og 16-bits atomindekser (maks 32 767 atomer). Denne utgaven bevarer den lynraske programvarerendereren fra 2.6b2, men oppgraderer hele arkitekturen til moderne 64-bits plattformer og henter inn flere av nøkkelfunksjonene kjent fra RasMol 2.7.5.

---

## 2. Nye funksjoner og forbedringer i denne utgaven

### A. 64-bits indeksering og storskala-rendering
* **64-bits atom- og gruppeindekser (`int64_t`):** Oppgradert fra originale 16-bits `short`-indekser til 64-bits heltall i `molecule.h` og `sdl_gui.h`. Dette fjerner 32 767-grensen og gjør det mulig å laste inn komplette ribosomer (f.eks. `4V5D`, >140 000 atomer) og viruskapsider med over 1 million atomer.
* **4K-sikret pikselbuffer:** `CreateImage()` allokerer en stabil pikselbuffer med 4K-kapasitet som gjør vindusmaksimering, minimering og gjenoppretting helt fritt for minnefeil.

### B. Moderne filformater og direkte PDB-nedlasting (`sdl_cif.c`, `sdl_fetch.c`)
* **Egen mmCIF-leser (`sdl_cif.c`):** Parser `_atom_site`-tabeller i moderne `.cif` (mmCIF)-filer med støtte for ubegrenset atomantall, flerbokstavs kjede-ID-er, B-faktorer, hetatomer, automatisk sentrering og kovalent bindingsberegning.
* **Direkte nedlasting fra RCSB PDB (`sdl_fetch.c`):** Velg **Fil → Hent fra PDB-ID...** (*File → Fetch PDB ID...*), skriv inn en 4-tegns PDB-kode (f.eks. `4HHB`, `1DWN`, `4V5D`, `7BV2`), og filen lastes automatisk ned til undermappen `Molecules/` og åpnes direkte i 3D.

### C. Anaglyf 3D-brillemodus og forbedret sylinderkvalitet (`sdl_anaglyph.c`, `pixutils.c`)
* **Anaglyf 3D (Rød/Cyan) (`sdl_anaglyph.c`):** Aktiveres under **Valg → Anaglyf 3D (Rød/Cyan)**. Beregner to separate kameravinkler (venstre øye i rød kanal, høyre øye i cyan kanal) for ekte 3D-dybde med rød/cyan-briller – fungerer både på **molekyler**, **3D-atomer** og **3D-atomkjerner**.
* **Avrundede sylinderender og anti-aliasing:** `DrawCylinder()` i `pixutils.c` tegner dybdesorterte endekuler i skjøtene, kombinert med sanntids kantutjevning (`Smooth3DCanvas` i `sdlwin.c`) for glatte `Sticks`- og `Backbone`-visninger.
* **Ren PNG-skjermbildeeksport:** Lagrer 3D-lerretet (uten toppmeny og konsoll) som tidsstemplede `.png`-filer direkte i `~/Bilder/rasmol/` (Linux/macOS) eller `%USERPROFILE%\Pictures\rasmol\` (Windows).

### D. Interaktiv avstands-/vinkelmåler og 3D-atom-/kjerneinspektør (`sdl_measure.c`, `sdl_atom3d.c`)
* **Interaktiv avstands- og vinkelmåler (`sdl_measure.c`):**
  * Hold inne **`Shift` + klikk** på to atomer for å tegne en 3D-målelinje og vise avstanden i Ångström (\(\text{\AA}\)).
  * Hold inne **`Shift` + klikk** på et tredje atom for å beregne og vise bindingsvinkelen i grader (\(^\circ\)).
  * **`Shift` + klikk** på bakgrunnen (eller et fjerde atom) nullstiller målingen.
* **3D-atomvisning (`sdl_atom3d.c`):** Klikk på et hvilket som helst atom i et molekyl (eller velg et grunnstoff fra periodesystemet) for å åpne en interaktiv 3D-Bohr-modell med roterende elektronskall, perspektiv, grunnstoffdata og full 3D-rotasjon/zoom.
* **3D-kjernevisning (`sdl_atom3d.c`):** Klikk på atomkjernen inne i atomvisningen for å zoome helt inn på protonene og nøytronene i 3D, med informasjon om massetall (\(A = Z + N\)), kvarkoppbygging (`uud` / `udd`) og sterk kjernekraft.
* **Komplett periodesystem:** Inneholder alle **118 grunnstoffer** (`H` til `Og`) med atommasse, elektronkonfigurasjon og nøytrontall.

### E. Brukergrensesnitt og flerspråklig støtte (`sdl_ui.c`, `sdl_lang.c`, `rasmol_help.py`)
* **Innebygd toppmeny, molekyl-infopanel og bunnkonsoll:** Rullegardinmenyer for *Fil*, *Visning*, *Farger*, *Valg*, *Konsoll*, *Språk* og *Hjelp*, høyrejustert molekyl-infopanel (filnavn, kjeder, grupper, atomer og bindinger) og kommandolinje med historikk (`Pil opp/ned`) og `Tab`-skjuling.
* **Indeksert språksystem (`Languages/*.lang`):** All grensesnitttekst lastes dynamisk fra `Languages/` ved oppstart, med øyeblikkelig språkbytte i toppmenyen og automatisk oppdagelse av nye `.lang`-filer.

---

## 3. Prosjektstruktur

| Fil / Mappe | Beskrivelse |
| :--- | :--- |
| `sdlwin.c` | Kjernebackend for SDL2-vindu, hendelsesløkke, mus/tastatur, anti-aliasing og pikselbuffer |
| `sdl_ui.c` | Toppmeny, rullegardiner, kommandolinje, molekyl-infopanel og PNG-eksport |
| `sdl_lang.c` | Språkmotor som leser `Languages/*.lang` og bygger dynamiske menyer |
| `sdl_atom3d.c` | 3D-atomvisning, 3D-kjernevisning, 118-grunnstofftabell og atomklikk |
| `sdl_anaglyph.c` | Stereoskopisk anaglyf 3D-rendering (rød/cyan) for molekyler, atomer og kjerner |
| `sdl_cif.c` | Egen mmCIF-parser (`.cif`) med 64-bits atomindekser for store biomolekyler |
| `sdl_fetch.c` | Nedlastingsmodul som henter `.cif`-strukturer fra RCSB PDB til `Molecules/` |
| `sdl_measure.c` | Interaktiv 3D avstands- (\(\text{\AA}\)) og vinkelmåler (\(^\circ\)) ved `Shift + klikk` |
| `sdl_gui.h` | Felles headerfil som knytter sammen alle SDL2-modulene |
| `rasmol_help.py` | Kryssplattform GUI (`tkinter`) for Hjelp, filvelger, PDB-ID-henting og Periodesystem |
| `Languages/` | Mappe med indekserte språkfiler (`norsk.lang`, `english.lang`, m.fl.) |
| `Molecules/` | Undermappe hvor nedlastede `.cif`-filer fra RCSB PDB lagres |
| `pixutils.c` / `render.c` | RasMols 3D-renderingsmotor med forbedrede, avrundede sylinderender |

---

## 4. Kompilering og installasjon på ulike plattformer

Programmet bruker kun **C (SDL2)** og **Python 3 (`tkinter`)**, og finner ressurser (`Languages/`, `Molecules/`, `rasmol.hlp`, `rasmol_help.py`) relativt til kjørbarfilen via `SDL_GetBasePath()`.

### A. Linux

#### 1. Installer avhengigheter
* **Arch Linux / Manjaro:**
  ```bash
  sudo pacman -S --needed base-devel sdl2 python tk
  ```
* **Ubuntu / Debian / Linux Mint:**
  ```bash
  sudo apt update
  sudo apt install build-essential libsdl2-dev python3 python3-tk
  ```
* **Fedora:**
  ```bash
  sudo dnf install gcc make SDL2-devel python3 python3-tkinter
  ```

#### 2. Kompiler og kjør lokalt
```bash
make clean && make
./rasmol 4HHB.pdb
```

#### 3. Valgfri global installasjon på Linux (`/usr/local`)
```bash
sudo install -Dm755 rasmol /usr/local/bin/rasmol
sudo install -Dm755 rasmol_help.py /usr/local/bin/rasmol_help.py
sudo install -Dm644 rasmol.hlp /usr/local/bin/rasmol.hlp
sudo mkdir -p /usr/local/bin/Languages /usr/local/bin/Molecules
sudo cp Languages/*.lang /usr/local/bin/Languages/
```

---

### B. Windows (MSYS2 / MinGW-w64)

1. Installer **MSYS2** fra `msys2.org` og åpne **MSYS2 UCRT64**-terminalen.
2. Installer kompilator, SDL2 og Python med Tkinter:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-tk make
   ```
3. Kompiler i prosjektmappen:
   ```bash
   make clean && make
   ```
4. Kopier `rasmol.exe`, `rasmol_help.py`, `rasmol.hlp`, `SDL2.dll` (fra `/ucrt64/bin/SDL2.dll`) samt mappene `Languages/` og `Molecules/` til samme mappe. Programmet kan nå startes direkte ved dobbeltklikk på `rasmol.exe`.

---

### C. macOS (Homebrew)

1. Installer Homebrew og nødvendige pakker:
   ```bash
   brew install sdl2 python-tk
   ```
2. Oppdater `Makefile` til å peke på Homebrews SDL2-sti (`$(sdl2-config --cflags)` og `$(sdl2-config --libs)`) og bygg:
   ```bash
   make clean && make
   ./rasmol 4HHB.pdb
   ```

---

## 5. Hvordan legge til et nytt språk

1. Kopier `Languages/english.lang` til f.eks. `Languages/deutsch.lang`.
2. Endre linje `0=` til navnet som skal vises i menyen (f.eks. `0=Deutsch`).
3. Oversett teksten etter `=` på linjene `1` til `102` (bruk ASCII-tegn `a-z`, `A-Z`, `0-9` for tekster som vises i 3D-vinduet).
4. Start RasMol på nytt – det nye språket dukker automatisk opp under **Språk / Language** i toppmenyen.
