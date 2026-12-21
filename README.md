# SmartInk Tags – CMY/CMYK Ink Optimization + ML + 3D Simulation + RL
**Computer Graphics & Intelligent Systems Project**  
*Implemented in Pure C with OpenGL and FreeGLUT*

---

## 1. Project Overview
**SmartInk Tags** is an interactive C + OpenGL (FreeGLUT) graphics application demonstrating how CMYK printing ink consumption can be minimized while preserving visual RGB colour appearance. Originally migrated from Blender to pure C and OpenGL, the application integrates:

1. **Classic CMYK Optimization Suite (Screens 1–10):**
   - Three commercial discount tags (`Light Blue 25% OFF`, `Medium Blue 50% OFF`, `Dark Blue 75% OFF`)
   - Dynamic RGB-to-CMY/CMYK conversion & custom RGB slider studio
   - Four-method comparison (`Baseline`, `UCR`, `GCR`, `Optimized CMYK`)
   - Graphical ink comparison bar charts, procedural QR code tag generation, and production cost analysis
2. **Supervised Machine Learning – KNN Colour Classification (`ml_classifier.c/.h`, Screen 11):**
   - Extracts **RGB** and **HSV** (`Hue`, `Saturation`, `Value` + circular `s*cos(H), s*sin(H)`) colour features
   - Classifies tags across **10 categories**: `Red`, `Orange`, `Yellow`, `Green`, `Cyan`, `Blue`, `Purple`, `Black`, `Grey`, `White`
   - Uses a documented **synthetic dataset** (`300` training samples + `120` unseen test samples exported to `data/color_train_synthetic.csv` and `data/color_test_synthetic.csv`)
   - Displays predicted category, confidence score, top-K nearest neighbours, interactive `K` selection (`1, 3, 5, 7, 9`), test accuracy, and a `10x10` confusion matrix
3. **Interactive 3D OpenGL SmartInk Printer Simulation (`sim3d.c/.h`, Screen 12):**
   - Genuine 3D scene built directly in C and OpenGL (`GL_DEPTH_TEST`, `GL_LIGHTING`, specular materials, `gluPerspective`, procedural `GL_TEXTURE_2D` platen grid)
   - Multi-part 3D geometry: industrial printer chassis, stainless platen bed, rotating feed/exit rollers, sliding Z-gantry with dual chrome X-axis rods, moving print head with 4 CMYK micro-nozzles & spray droplets, 4 dynamic CMYK ink cartridges, operator console with status LED, and an extruded 3D hang tag with thickness, eyelet ring, and live progressive colour printing
   - Interactive mouse orbit rotation, wheel/right-drag zoom, camera presets (`Iso`, `Front`, `Top`, `Side`), print speed control, Start/Pause/Reset, and live RL vs Baseline ink mode
   - RGB presets, draggable sliders, typed values with `0-255` validation, a live colour preview, CMYK readout, and print progress
4. **Reinforcement Learning – Tabular Q-Learning Ink Optimizer (`rl_optimizer.c/.h`, Screen 13):**
   - **Agent:** SmartInk Q-Learning optimization agent
   - **Environment:** Simulated subtractive CMYK tag printing environment (`C_eff = min(1, C + K)`)
   - **State Space (192 discrete states):** Remaining neutral grey opportunity × colour error direction × ink ratio × Total Area Coverage (TAC) load
   - **Action Space (11 discrete actions):** `C ±0.025`, `M ±0.025`, `Y ±0.025`, `K ±0.025`, `GCR Coarse (±0.04)`, `GCR Fine (±0.015)`, `Hold / Converge`
   - **Reward System:** Potential-based shaping rewarding ink savings and high colour accuracy/print quality while penalizing colour drift, high TAC, and highlight black graininess
   - **Learning & Persistence:** Trains across `800` epsilon-greedy episodes (`ε: 0.90 -> 0.05`, `α = 0.18`, `γ = 0.90`), logs per-episode rewards for plotting, and persists the learned Q-table to `data/rl_qtable.dat`
5. **Integrated ML + RL + 3D Comparison (`Screen 14`):**
   - Connects User RGB Selection $\rightarrow$ KNN Classification $\rightarrow$ CMYK Conversion $\rightarrow$ RL Q-Learning Optimization $\rightarrow$ Before/After Comparison $\rightarrow$ 3D Printer Visualization

---

## 2. Project File Structure

```
smartink_tags/
│
├── src/                     # Application C sources, including navigation and RGB input validation
├── include/                 # Application headers and bundled include/GL FreeGLUT headers
├── tests/                   # Optimization, ML/RL, navigation, RGB input and printer tests
├── data/                    # Synthetic color datasets and saved RL Q-table
├── lib/                     # Bundled FreeGLUT libraries
├── freeglut.dll             # FreeGLUT runtime library
├── libfreeglut.dll          # FreeGLUT runtime library (compatibility copy)
├── smartink_tags.exe        # Built application
├── Makefile                 # MinGW GCC build and test targets
├── build.bat                # One-click Windows build & run script
└── .vscode/                 # VS Code build and debug configurations
```

---

## 3. How to Build and Run

### Option A: One-Click Windows Script
Double-click `build.bat` or run in Command Prompt:
```cmd
cd C:\path\to\SmartInk-Tags-CMYK-Optimization
build.bat
```

### Option B: MinGW GCC Command Line
```powershell
gcc -Wall -Wextra -O2 -Iinclude src\main.c src\dashboard.c src\navigation.c src\printer_input.c src\optimization.c src\color_conversion.c src\ml_classifier.c src\rl_optimizer.c src\sim3d.c -o smartink_tags.exe -Llib -lfreeglut -lopengl32 -lglu32 -lm
.\smartink_tags.exe
```

### Option C: Run Automated Verification Tests
```powershell
mingw32-make test
```

### Option D: Batch Capture All 14 OpenGL Screenshots
```powershell
.\smartink_tags.exe --capture
```

---

## 4. Navigation & Interactive Controls

| Key / Input | Action |
| :--- | :--- |
| **`[1]` – `[9]`, `[0]`** | Jump to Screens 1–10 (Original Project Views) |
| **`[F1]` – `[F4]`** | Jump to Screens 11–14 (`11. ML`, `12. 3D`, `13. RL`, `14. Comp`) |
| **Top Tab Bar** | Click any of the 14 tabs directly |
| **Back / Home buttons** | Back returns to the previous screen; Home returns to the dashboard |
| **`[N]` / `[P]`** | Next / Previous Screen |
| **`[M]`** | Return to Main Menu |
| **`[Esc]` / `[Backspace]`** | Back; Backspace deletes typed RGB input while an RGB field is active |
| **Mouse Left-Drag (3D viewport)** | Orbit / Rotate 3D Printer Camera |
| **Mouse Wheel / Right-Drag / `+` `-`** | Zoom 3D Camera In / Out |
| **3D RGB controls** | Choose a preset, drag RGB sliders, or click a channel, type `0-255`, and press Enter |
| **3D print controls** | Choose Baseline/RL mode and speed; click Start, Pause, or Reset; Space toggles start/pause |
| **`[T]`** | Retrain Q-Learning RL Agent (800 episodes) |
| **`[C]`** | Capture all 14 OpenGL screens as `.bmp` images |
| **`[R]`** | Select the Medium Blue (50% OFF) preset |
| **`[Q]`** | Exit application |

---

## 5. Verification Results Summary

- **Reference Benchmarks (`test_optimization.exe`):** 5 / 5 tests passed (Light Blue `8.64%`, Medium Blue `18.44%`, Dark Blue `24.35%`).
- **KNN Classifier (`K = 5`):** `88.33%` (`106 / 120`) accuracy on unseen synthetic test samples across 10 classes; Light/Medium/Dark Blue all classify as `Blue`.
- **Q-Learning Agent (`800` episodes):** Average episode reward improved from `-12.84` (early exploration) to `+9.30` (converged policy), saving `26.96%` (Light Blue), `27.88%` (Medium Blue), and `35.13%` (Dark Blue) ink while maintaining `98.5%–100.0%` colour accuracy.
- **Note on Models:** The KNN dataset is a documented synthetic dataset generated across RGB/HSV regions with noise, and the RL environment models subtractive optical ink equivalence mathematically rather than measuring physical press prints.
- **Responsive layout:** The UI keeps its design aspect ratio and scales uniformly, centering the content when the resized window has a different aspect ratio.
- **Calculation stability:** UI and printer controls do not modify the existing optimization, KNN, or Q-learning calculation implementations.
