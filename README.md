# pedalboard-dsp

An open-source C++20 / JUCE monorepo of real-time guitar effect plugins.

![Guitar Distortion UI](docs/images/guitar-distortion.png)

## Suite Roadmap
- [x] **Guitar Distortion** — Multi-mode nonlinear waveshaper with asymmetric bias, post-clipping tone shaping, and parallel dry/wet blending.

---

## Guitar Distortion

### Controls

| Parameter | Range | Description |
| :--- | :--- | :--- |
| **Drive** | `0 dB` to `+36 dB` | Pre-waveshaper input gain staging into the nonlinear clipping stage. |
| **Clipping Mode** | `Soft - tanh` , `Soft - tanh (asymmetric)` , `Soft - cubic` , `Hard` | Selects clipping type (see Implementation Notes below). |
| **Tone** | `800 Hz` to `12 kHz` | Post-distortion low-pass filter. |
| **Mix** | `0%` to `100%` | Parallel dry/wet blend. |
| **Trim** | `-24 dB` to `+6 dB` | Output level compensation. |

### Implementation Notes
* **Clipping Modes:**
  * **Soft - tanh:** Symmetric hyperbolic tangent (`tanh(x)`) for smooth, rounded saturation.
  * **Soft - tanh (asymmetric):** Shifts the signal by a bias before `tanh` (`tanh(x + b) - tanh(b)`) so positive and negative peaks clip unevenly, then subtracts the static bias offset to prevent DC drift and scales by `0.85` (~`-1.4 dB`) to keep output loudness consistent.
  * **Soft - cubic:** Clamped third-order polynomial (`f(x) = x - x^3 / 3` for `|x| <= 1`) for gentler saturation, scaled by `1.15` to compensate for its lower `2/3` peak output (~`-2.3 dB` net peak).
  * **Hard:** Symmetric threshold clamping (`clamp(x, -T, T)`) for sharp, aggressive clipping, scaled by `0.85` (~`-1.4 dB`) to match perceived loudness against the soft-clipping modes.
* **Parameter Smoothing:** Gain, filter cutoff, and dry/wet mix parameters use smoothed value interpolation to prevent zipper noise during automation or rapid knob turns.

---

## Installation (Windows VST3)
1. Download the latest `pedalboard-dsp-Windows-vX.X.X.zip` from the [Releases](../../releases) page.
2. Extract `Guitar Distortion.vst3` directly into your system VST3 directory:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
3. Rescan plugins in your DAW.

---

## Building from Source

### Prerequisites
* **CMake** `3.22` or higher
* **Visual Studio 2022 / 2026** with the *Desktop development with C++* workload (C++17/20)
* **Git** (JUCE `9.0.6` is fetched automatically via CMake `FetchContent`)

### Build Commands
```bash
git clone https://github.com/bert-martin/pedalboard-dsp.git
cd pedalboard-dsp
cmake -B build -A x64
cmake --build build --config Release --parallel
```
Compiled `.vst3` bundles are output to `build/<plugin_target>/<plugin_target>_artefacts/Release/VST3/`.

---

## License
Distributed under the **GNU Affero General Public License v3.0 (AGPLv3)** in compliance with JUCE 9 open-source licensing. See `LICENSE` for full terms.
