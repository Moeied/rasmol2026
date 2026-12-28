# RasMol 2026 – Modern SDL2 & 64-Bit Edition

> **Author & Maintainer (RasMol 2026 Modernization & Interactive 3D Chemistry Suite):** **Muaed Mahmod Hassan**
> **Latest Release (`v2026.5.1`):** Includes the dedicated **3D Simulation** top menu, **3D Acid-Base Titration**, **g/mol Stoichiometry Calculator**, **3D IR Spectroscopy**, and **Dynamic Help Overlay**.


A modernized, cross-platform 3D molecular, atomic, and nuclear visualizer built upon the classic **RasMol v2.6b2** engine—extended with true 32-bit SDL2 graphics, 64-bit indexing for macromolecular complexes (>1 million atoms), native mmCIF support, Red/Cyan Anaglyph 3D mode, direct RCSB PDB fetching, and interactive distance, angle, 3D atom, and 3D nucleus inspection.

---

## 1. Background and Original Attribution

* **Original Software:** RasMol v2.6b2 (August 1995)
* **Original Author:** Roger Sayle (Biomolecular Structures Group, Glaxo Research and Development, Greenford, Middlesex, United Kingdom)
* **Historical Significance:** RasMol pioneered structural bioinformatics and molecular graphics in the 1990s, renowned for its blazingly fast software-based 3D rendering of proteins, DNA, and small molecules without requiring dedicated 3D hardware.

The original Unix/Linux release relied on legacy X11 (`Xlib`), 8-bit color palettes, and 16-bit atom indices (capped at 32,767 atoms). This edition preserves the fast software renderer of 2.6b2 while upgrading the architecture to modern 64-bit platforms and incorporating key capabilities introduced in RasMol 2.7.5.

---

## 2. New Features and Enhancements

### A. 64-Bit Indexing and Large-Scale Rendering
* **64-Bit Atom and Group Indices (`int64_t`):** Upgraded from the original 16-bit `short` indices to 64-bit integers in `molecule.h` and `sdl_gui.h`. This removes the 32,767-atom limit, enabling full ribosomes (e.g., `4V5D`, >140,000 atoms) and viral capsids with over 1 million atoms to load smoothly.
* **4K-Protected Pixel Buffer:** `CreateImage()` allocates a stable 4K-capable pixel buffer, making window maximization, minimization, and restoration completely immune to buffer reallocation crashes.

### B. Modern File Formats and Direct PDB Fetching (`sdl_cif.c`, `sdl_fetch.c`)
* **Native mmCIF Parser (`sdl_cif.c`):** Parses `_atom_site` tables in modern `.cif` (mmCIF) files with support for unlimited atom counts, multi-character chain IDs, B-factors, hetero atoms, automatic centering, and covalent bond calculation.
* **Direct RCSB PDB Download (`sdl_fetch.c`):** Select **File → Fetch PDB ID...**, enter a 4-character PDB code (e.g., `4HHB`, `1DWN`, `4V5D`, `7BV2`), and the structure is automatically downloaded into the `Molecules/` directory and opened in 3D.

### C. Anaglyph 3D Stereo Mode and Cylinder Quality (`sdl_anaglyph.c`, `pixutils.c`)
* **Anaglyph 3D (Red/Cyan) (`sdl_anaglyph.c`):** Enabled via **Options → Anaglyph 3D (Red/Cyan)**. Renders two distinct camera angles (left eye in the red channel, right eye in the cyan channel) for true stereoscopic 3D depth with red/cyan glasses—working across **molecules**, **3D atoms**, and **3D atomic nuclei**.
* **Rounded Cylinder End-Caps and Anti-Aliasing:** `DrawCylinder()` in `pixutils.c` renders depth-sorted spherical end-caps at bond joints, paired with real-time edge anti-aliasing (`Smooth3DCanvas` in `sdlwin.c`) for smooth `Sticks` and `Backbone` representations.
* **Clean PNG Snapshot Export:** Saves the 3D viewport (excluding the top menu bar and bottom console) as timestamped `.png` files directly into `~/Pictures/rasmol/` or `~/Bilder/rasmol/` (Linux/macOS) or `%USERPROFILE%\Pictures\rasmol\` (Windows).

### D. Interactive Distance/Angle Measurement and 3D Atom/Nucleus Inspector (`sdl_measure.c`, `sdl_atom3d.c`)
* **Interactive Distance and Angle Measurement (`sdl_measure.c`):**
  * Hold **`Shift` + click** on two atoms to draw a 3D dashed measurement line and display the exact distance in Ångströms ($\text{\AA}$).
  * Hold **`Shift` + click** on a third atom to calculate and display the bond angle in degrees ($^\circ$).
  * **`Shift` + click** on the background (or a fourth atom) clears the active measurement.
* **3D Atom Inspector (`sdl_atom3d.c`):** Click any atom in a molecule (or pick an element from the Periodic Table) to launch an animated 3D Bohr model featuring orbiting electron shells, 3D perspective, elemental properties, and full 3D rotation/zoom.
* **3D Nucleus Inspector (`sdl_atom3d.c`):** Click the atomic nucleus inside the Atom Inspector to zoom into the protons and neutrons in 3D, displaying mass number ($A = Z + N$), quark composition (`uud` / `udd`), and strong nuclear force details.
* **Complete Periodic Table:** Includes all **118 elements** (`H` through `Og`) with atomic mass, electron configuration, and neutron count.

### E. User Interface and Multilingual Support (`sdl_ui.c`, `sdl_lang.c`, `rasmol_help.py`)
* **Built-In Menu Bar, Molecule Info Panel, and Console:** Dropdown menus for *File*, *Display*, *Colours*, *Options*, *3D Simulation*, *Console*, *Language*, and *Help* (gathering all 12 interactive 3D chemistry & physics simulators, the Interactive Lab Quiz, and Markdown/CSV Lab Report Export under one dedicated top-level menu), a right-aligned Molecule Info panel (filename, chains, groups, atoms, and bonds), and a command console with history (`Up/Down` arrows) and `Tab` toggle.
* **Indexed Localization System (`Languages/*.lang`):** All UI strings are loaded dynamically from `Languages/` at startup, allowing instant language switching from the top menu and automatic discovery of new `.lang` files.

---

### F. 3D Chemical Reaction Simulator (`sdl_reaction.c`)
* **Interactive 3-Phase Reaction Animation:** Launch via **Options → Chemical Reaction 3D...** (using a clickable Periodic Table builder or preset reactions) or directly from the bottom console using `react <equation>` (e.g., `react 2H + O -> H2O`, `react Na + Cl -> NaCl`, `react C + 4H -> CH4`).
* **Covalent Sharing & Ionic Electron Transfer:** Automatically evaluates Pauling electronegativity differences ($\Delta\chi$) to animate either **ionic electron transfer** (with `+`/`-` ion charges) or **covalent figure-eight shared electron pairs**, culminating in **3D VSEPR molecular geometry** (linear $180^\circ$, bent $104.5^\circ$, trigonal planar $120^\circ$, pyramidal $107^\circ$, tetrahedral $109.5^\circ$).
* **Important — Case-Sensitive Element Symbols:** Chemical formulas and equations are **strictly case-sensitive**. Always write standard IUPAC symbols with an uppercase first letter and lowercase second letter:
  * **Valid:** `H`, `O`, `Na`, `Cl`, `Mg`, `Fe` (e.g., `react Na + Cl -> NaCl`, `react 2H + O -> H2O`)
  * **Invalid:** `h`, `o`, `na`, `NA`, `cl`, `CL` (lowercase or all-caps symbols will not be recognized)
* **Controls:** Drag with the left mouse button to rotate in 3D, scroll the mouse wheel to zoom, press **`Space`** to pause/resume, **`Ctrl+R`** (or **`F5`**) to restart the reaction, and **`Esc`** to return to the molecule viewport.

---

### G. 3D Enzyme Catalysis Simulator (`sdl_enzyme.c`)
* **4-Phase Catalytic Cycle Animation:** Launch via **Options → Enzyme Catalysis 3D...** or from the bottom console using `enzyme <model>` (e.g., `enzyme current`, `enzyme sucrase`, `enzyme carbonic`, `enzyme catalase`, `enzyme synthase`, `enzyme inhibitor`).
* **Automatic PDB / mmCIF Active-Site Detection (`enzyme current`):** Analyzes any loaded `.pdb` or `.cif` enzyme structure (such as `1HEW` or `1CA2`), automatically locates the catalytic pocket from bound ligands/cofactors (`HETATM`) or catalytic residues (`His`, `Asp`, `Glu`, `Ser`, `Cys`), and animates substrate binding, **induced fit**, transition-state conversion, and product release.
* **Built-In Enzyme Architectures:** Includes distinct 3D enzyme models for **Sucrase** (bilobed hydrolase), **Carbonic Anhydrase** ($	ext{Zn}^{2+}$ funnel metalloenzyme), **Catalase** (4-lobed tetramer with Heme-$	ext{Fe}^{3+}$), **Synthase** (articulated pincer condensation), and **Competitive Inhibitor** (showing active-site blocking and electrostatic substrate repulsion).
* **Atomic & Electronic Detail + Color Legend:** Displays substrates, $	ext{H}_2	ext{O}$, inhibitors, catalytic side chains, and products with atomic nuclei (protons & neutrons), valence electron shells, and figure-eight shared catalytic electron pairs, accompanied by a localized color legend in the bottom-right corner and the active enzyme name in the bottom-left corner.

---

### H. Hydrogen Bonds, Salt Bridges & Metal Coordination (`sdl_hbonds.c`)
* **Automatic 3D Interaction Detection:** Toggle via **Display → H-Bonds & Interactions** or run `hbonds` / `hbonds ligand` in the console.
* **Color-Coded 3D Dashed Lines:** Detects **hydrogen bonds** ($2.45	ext{--}3.45	ext{ \AA}$, light blue), electrostatic **salt bridges** between `Lys`/`Arg`/`His` and `Asp`/`Glu` ($\le 4.0	ext{ \AA}$, yellow), and **metal coordination** for `Fe`, `Zn`, `Mg`, `Ca`, `Cu`, and `Mn` ($1.75	ext{--}2.75	ext{ \AA}$, magenta), with a live count legend in the bottom-left corner.

### I. 3D Orbitals & Hybridization Simulator (`sdl_orbitals.c` & `sdl_atom3d.c`)
* **3-Phase Orbital Hybridization:** Launch via **Options → 3D Orbitals & Hybridization...** or run `orbital <molecule>` (supports `sp3`, `sp2`, `sp`, `benzene`, as well as custom molecules like `H2O`, `NH3`, `BF3`, `CO2`, and `CCl4`).
* **Labeled Orbitals & Shells:** Displays orbital names directly on each 3D lobe (`2s`, `2px`, `1 sp3`, `2 sp3 (LP)`, `1 sp2`, `2py (pi)`, `2pz (pi)`) as well as shell/subshell labels (`K (1s)`, `L (2s 2p)`, `M (3s 3p 3d)`, `N (4s 4p 4d 4f)`) on every ring in the 3D Atom Inspector.

### J. Functional Groups & Chiral Center Analyzer (`sdl_funcgroups.c`)
* **Organic & Biochemistry Highlighting:** Toggle via **Colours → Functional Groups & Chiral** or run `groups` / `chiral` in the console.
* **3D Markers & Live Counts:** Highlights **carboxyl/carbonyl** (`-COOH`/`C=O`, red), **amino** (`-NH2`/`-NH3+`, blue), **hydroxyl/thiol** (`-OH`/`-SH`, green), **aromatic rings** (purple), **phosphate groups** (`-PO4`, orange), and **chiral centers** (yellow 3D stars on asymmetric $sp^3$ carbons).

### K. 3D Electrochemistry & Redox Cell Simulator (`sdl_electrochem.c`)
* **Interactive Half-Cells & External Circuit:** Launch via **Options → 3D Electrochemistry & Redox...** or run `electrochem <cell>` (`daniell`, `electrolysis`, `liion`, or custom redox couples such as `electrochem Mg | Mg2+ || Ag+ | Ag` with automatic standard cell potential $E^\circ$ calculation).
* **Real-Time Particle Flow:** Animates oxidation at the anode, electron flow through the external wire, reduction at the cathode, ion migration across the salt bridge, and $	ext{H}_2$/$	ext{O}_2$ gas evolution.

### L. 3D Crystal Lattices & Unit Cells (`sdl_crystal.c`)
* **Solid-State Chemistry Visualizer:** Launch via **Options → 3D Crystal Lattices & Unit Cells...** or run `crystal <material>` (`nacl`, `diamond`, `graphite`, `ice`, or custom crystals like `MgO`, `KBr`, `LiF`, `Si`, and `Ge`).
* **Unit Cell & Bonding Detail:** Renders a 3D unit cell wireframe, thermal lattice vibrations, ionic/covalent/hydrogen bonds, and delocalized $\pi$-electrons moving across hexagonal graphite sheets.

---

### M. Dynamic Chemical Reaction Predictor, Energy Diagram & Equilibrium (`sdl_predict.c` & `sdl_reaction.c`)
* **Reactants-Only Prediction (`predict <reactants>` / Options → Predict Reaction...):** Uses algorithmic valence, electronegativity ($\Delta\chi$), and conservation laws across all 118 elements to predict whether a reaction occurs spontaneously, balance products, estimate reaction conditions ($T$, $P$, catalyst) and reaction time, and animate complete multi-atom molecules (`CH4`, `O2`, `CO2`, `H2O`, `C2H4`, `C2H4Br2`, etc.) in 3D.
* **Live Energy Diagram ($E_a$ & $\Delta H$) with Interactive $T$ & Catalyst:** Displays a real-time activation energy profile in the bottom-right corner; press **`+`/`-`** (or Up/Down) to adjust temperature and **`Ctrl+K`** to toggle a catalyst that lowers $E_a$.
* **Limiting Reactant & Excess Detection:** Entering unbalanced quantities (e.g., `predict 4Na + Cl2` or `predict 3H2 + O2`) automatically identifies the limiting reactant, leaves unreacted excess atoms/molecules visible in 3D, and reports the exact excess count.
* **Dynamic Chemical Equilibrium (`<->`) & Le Chatelier's Principle:** Supports reversible reactions (e.g., `react N2 + 3H2 <-> 2NH3` or `react 2NO2 <-> N2O4`) with live pressure stepping (**`Ctrl+P`**) and temperature shifts.
* **Organic Addition Reactions:** Automatically detects unsaturated alkenes/alkynes ($\text{C}_n\text{H}_{2n}$ / $\text{C}_n\text{H}_{2n-2}$) and simulates $\pi$-bond addition with $\text{H}_2$, $\text{Br}_2$, $\text{Cl}_2$, $\text{HX}$, or $\text{H}_2\text{O}$ across multi-carbon chains.
* **Real Mass & Stoichiometry Calculator (`g` / `mol` Inputs):** Supports real laboratory quantities such as `predict 5g Na + 10g Cl2`, `predict 8g CH4 + 32g O2`, or `predict 0.5mol N2 + 2mol H2`. Automatically computes molar masses ($M$) from all 118 elements, identifies the limiting reactant, calculates theoretical product yield in grams and moles, and displays exact excess mass remaining in a dedicated blue stoichiometry card alongside the 3D simulation.

---

* **Ideal Gas Law Calculator ($PV = nRT$):** Supports gas volumes in liters (`L`) and pressure/temperature conditions (`predict 2L N2 + 6L H2 at 2atm` or `predict 5L CH4 + 10L O2 at 200kPa, 350K`), converting volumes via $n = PV/(RT)$ and reporting product yields in grams, moles, and liters.
* **Organic Substitution & Elimination Mechanisms ($S_N1$, $S_N2$, E2):** Automatically classifies haloalkanes (`CH3Br`, `C2H5Br`, `C4H9Br`) with nucleophiles/bases (`NaOH`, `H2O`, `NaCN`, `NH3`) into 1-step $S_N2$ backside attack with Walden inversion, 2-step $S_N1$ solvolysis via a planar carbocation, or E2 anti-periplanar elimination.

---

### N. 3D Acid-Base Titration & Live pH Curve (`sdl_titration.c`)
* **Interactive Virtual Titration Lab:** Launch via **3D Simulation → 3D Acid-Base Titration & pH Curve...** or run `titrate` (`titrate hcl`, `titrate ch3cooh`, `titrate h2so4`, `titrate nh3`) in the console.
* **3D Burette, Magnetic Stirrer & Real-Time pH Curve:** Animates a graduated 3D burette with rotating stopcock, falling titrant droplets, a spinning magnetic stir bar inside the Erlenmeyer flask, dynamic indicator color transitions (**Phenolphthalein** pH 8.2 or **Bromothymol Blue** pH 6.0–7.6 via **`Ctrl+I`**), 3D $	ext{H}_3	ext{O}^+$/$	ext{OH}^-$/$	ext{H}_2	ext{O}$ molecular clusters, and a synchronized titration curve ($0	ext{--}55	ext{ mL}$) marking the equivalence point.

### O. 3D IR Spectroscopy & Molecular Vibrations (`sdl_irspec.c`)
* **Real-Time 3D Vibrational Modes & Transmission Spectrum ($4000	ext{--}500	ext{ cm}^{-1}$):** Launch via **3D Simulation → 3D IR Spectroscopy & Vibrations...** or run `ir <formula>` (`ir h2o`, `ir co2`, `ir ethanol`, `ir acetone`, `ir pdb`, or any custom formula such as `ir CH3COOH`, `ir C2H4`, `ir NH3`).
* **Dipole Selection Rules & Peak Navigation:** Animates symmetric stretching, asymmetric stretching, scissoring/bending, and functional-group vibrations (`O-H`, `C=O`, `C-H`, `C-O`, `N-H`) in 3D, highlighting IR-active ($\Delta\mu 
eq 0$) vs. IR-inactive ($\Delta\mu = 0$) modes and the fingerprint region ($<1500	ext{ cm}^{-1}$). Use **Left/Right Arrow** keys to step through absorption peaks.

### P. Usability Enhancements (`Home`/`F2` Reset & Dynamic `help` Card)
* **Universal Camera Reset (`Home` or `F2`):** Pressing **`Home`** (or **`F2`**) instantly resets camera rotation and zoom across every 3D simulator as well as the main 3D molecule viewport.
* **Dynamic Two-Column `help` / `commands` Overlay:** Typing `help` (or `commands` / `?`) in the bottom console opens an auto-sizing, word-wrapped quick-reference card summarizing all chemistry commands and keyboard shortcuts.

### Q. 3D NMR Spectroscopy ($^1\text{H}$ & $^{13}\text{C}$, `sdl_nmr.c`)
* **Interactive $^1\text{H}$-NMR ($0\text{--}12\text{ ppm}$) & $^{13}\text{C}$-NMR ($0\text{--}220\text{ ppm}$):** Toggle between proton and carbon spectra with **`Tab`**, showing chemical shifts ($\delta$), $n+1$ spin-spin splitting multiplets (singlet, doublet, triplet, quartet), stepwise integration curves, TMS reference ($0.0\text{ ppm}$), and real-time Larmor spin precession + FID signal.

### R. 3D Mass Spectrometry & Fragmentation (`sdl_ms.c`)
* **70 eV Electron Impact (EI-MS) & Real-Time 3D Bond Cleavage:** Simulates an incoming 70 eV electron beam ionizing the molecule and cleaving specific bonds in 3D for every $m/z$ peak—separating the glowing charged fragment cation (`+`) from the neutral radical fragment alongside a live $m/z$ intensity bar spectrum.

### S. 3D Conformational Analysis (`sdl_conform.c`)
* **C–C Torsion Rotation, Live Newman Projection & Cyclohexane Ring-Flip:** Rotates around the C2–C3 single bond (`ethane`, `propane`, `butane`, `dichloroethane`) with a synchronized 2D Newman projection and torsional energy curve ($\text{kJ/mol}$), or animates the full 3D cyclohexane/methylcyclohexane chair $\leftrightarrow$ half-chair $\leftrightarrow$ twist-boat ring-flip highlighting axial vs. equatorial 1,3-diaxial strain.

### T. 3D Phase Diagram & State Changes (`sdl_phase.c`)
* **3D Molecular Particle Box & Interactive $P/T$ Phase Diagram:** Visualizes real 3D molecules ($\text{H}_2\text{O}$, $\text{CO}_2$, $\text{N}_2$, $\text{C}_2\text{H}_5\text{OH}$) transitioning between crystalline **Solid**, flowing **Liquid**, high-energy **Gas**, and **Supercritical Fluid**, complete with triple point, critical point, and automatic temperature sweep (**`A`**).

### U. 3D Radioactive Decay & Half-Life (`sdl_decay.c`)
* **Nuclear Decay Modes ($\alpha$, $\beta^-$, $\beta^+$, $\gamma$) & Exponential Curve $N(t) = N_0(1/2)^{t/T_{1/2}}$:** Animates proton/neutron nuclei scaled by mass number $A$ emitting $\alpha$ ($^4\text{He}^{2+}$), $\beta^-$ ($e^-$), $\beta^+$ ($e^+$), or $\gamma$ photons in 3D while tracking parent vs. daughter percentages across $0\text{--}5\,T_{1/2}$.

### V. Interactive Graph Clicking, Lab Quiz & Report Export (`sdl_labtools.c`)
* **Direct Mouse Clicking on All Graphs & Spectra:** Click directly on peaks in IR, NMR, or MS, along the titration pH curve, conformational energy curve, $P/T$ phase diagram, or radioactive half-life curve to inspect any point immediately.
* **Interactive Lab Challenge / Quiz Mode (`quiz`):** Built-in 8-topic chemistry quiz overlay with clickable multiple-choice options (`1`–`4`), instant explanations, and live score tracking.
* **Markdown & CSV Lab Report Export (`report`):** Saves timestamped `.md` lab reports and `.csv` data tables into `Reports/` from any active simulation or loaded structure.



---

## 3. Project Structure

| File / Directory | Description |
| :--- | :--- |
| `sdlwin.c` | Core SDL2 display backend, event loop, mouse/keyboard handling, anti-aliasing, and pixel buffer |
| `sdl_ui.c` | Top menu bar, dropdowns, command console, molecule info panel, and PNG export |
| `sdl_lang.c` | Localization engine loading `Languages/*.lang` and building dynamic menus |
| `sdl_atom3d.c` | 3D atom viewer, 3D nucleus viewer, 118-element table, and atom picking |
| `sdl_anaglyph.c` | Stereoscopic Red/Cyan Anaglyph 3D renderer for molecules, atoms, and nuclei |
| `sdl_cif.c` | Native mmCIF (`.cif`) parser with 64-bit atom indexing for large macromolecules |
| `sdl_fetch.c` | Downloader module fetching `.cif` structures from RCSB PDB into `Molecules/` |
| `sdl_measure.c` | Interactive 3D distance ($\text{\AA}$) and bond angle ($^\circ$) measurement via `Shift + click` |
| `sdl_gui.h` | Shared header uniting all SDL2 GUI and extension modules |
| `rasmol_help.py` | Cross-platform GUI (`tkinter`) for Help, file dialog, PDB ID fetcher, and Periodic Table |
| `Languages/` | Directory containing indexed language files (`english.lang`, `norsk.lang`, etc.) |
| `Molecules/` | Directory where downloaded `.cif` structures from RCSB PDB are stored |
| `pixutils.c` / `render.c` | RasMol's 3D rendering engine with rounded cylinder end-caps |

---

## 4. Building and Installation

This project relies solely on **C (SDL2)** and **Python 3 (`tkinter`)**, locating resources (`Languages/`, `Molecules/`, `rasmol.hlp`, `rasmol_help.py`) relative to the executable via `SDL_GetBasePath()`.

### A. Linux

#### 1. Install Dependencies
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

#### 2. Compile and Run Locally
```bash
make clean && make
./rasmol 4HHB.pdb
```

#### 3. Optional System-Wide Installation (`/usr/local`)
```bash
sudo install -Dm755 rasmol /usr/local/bin/rasmol
sudo install -Dm755 rasmol_help.py /usr/local/bin/rasmol_help.py
sudo install -Dm644 rasmol.hlp /usr/local/bin/rasmol.hlp
sudo mkdir -p /usr/local/bin/Languages /usr/local/bin/Molecules
sudo cp Languages/*.lang /usr/local/bin/Languages/
```

---

### B. Windows (MSYS2 / MinGW-w64)

1. Install **MSYS2** from `msys2.org` and open the **MSYS2 UCRT64** terminal.
2. Install the compiler, SDL2, and Python with Tkinter:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-tk make
   ```
3. Compile inside the project directory:
   ```bash
   make clean && make
   ```
4. Copy `rasmol.exe`, `rasmol_help.py`, `rasmol.hlp`, `SDL2.dll` (from `/ucrt64/bin/SDL2.dll`), and the `Languages/` and `Molecules/` directories into the same folder. Launch by double-clicking `rasmol.exe`.

---

### C. macOS (Homebrew)

1. Install Homebrew and required dependencies:
   ```bash
   brew install sdl2 python-tk
   ```
2. Update `Makefile` to point to Homebrew's SDL2 flags (`$(sdl2-config --cflags)` and `$(sdl2-config --libs)`) and compile:
   ```bash
   make clean && make
   ./rasmol 4HHB.pdb
   ```

---

## 5. Adding a New Language

1. Copy `Languages/english.lang` to e.g. `Languages/deutsch.lang`.
2. Update line `0=` to the language name displayed in the menu (e.g., `0=Deutsch`).
3. Translate the text after `=` on lines `1` through `320` (use ASCII characters `a-z`, `A-Z`, `0-9` for labels rendered inside the 3D viewport).
4. Restart RasMol—the new language will automatically appear under **Language** in the top menu bar.

---

## Author & Credits
* **RasMol 2026 Modernization, SDL2 Architecture & Interactive 3D Chemistry Engines:** **Muaed Mahmod Hassan**
* **Original RasMol Molecular Graphics Engine:** Roger Sayle
