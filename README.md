# OSS CAD Suite Launcher

A standalone, statically linked Windows C++20 GUI launcher for the [YosysHQ OSS CAD Suite](https://github.com/YosysHQ/oss-cad-suite-build), built on a reusable dark-mode Win32 UI static library (`fpga_ui`).

## Quickstart (Prebuilt Binary)

1. Download **`OSS-CAD-Launcher.exe`** from the [Releases](https://github.com/anakin-jaywalker/oss-cad-suite-launcher/releases) page.
2. Drop it directly into your extracted `oss-cad-suite\` folder (right next to `start.bat` and `environment.bat`).
3. Double-click **`OSS-CAD-Launcher.exe`**.

No installation, no registry edits, and no external DLLs required—it auto-detects its own folder, configures `YOSYSHQ_ROOT`, `VERILATOR_ROOT`, `GTK_*`, `QT_*`, and `PATH`, and is ready to use immediately.

## Features

- **Portable Workspace Picker (`Browse Folder...`):** Point the launcher to any FPGA projects folder on your machine (persisted in `launcher.cfg` next to the `.exe`), and it automatically lists all project subfolders.
- **`Examples` Quick-Jump:** One-click access to OSS CAD Suite's bundled `examples\` directory (defaults to `quickstart`).
- **Live Folder Inspector:** Automatically counts `.sv`/`.v` RTL files, `.sby` formal specs, and `.vcd`/`.fst` waveforms in the selected folder.
- **One-Click Terminals & Tools:** Launch **PowerShell**, **Command Prompt**, **GTKWave**, or **Windows Explorer** in the selected project folder with all OSS CAD Suite variables pre-loaded.
- **Guided FPGA Workflows & Learning Console:**
  - **Toolchain Check:** Verifies `verilator_bin`, `yosys`, `nextpnr-ecp5`, `sby`, `g++`, and `cmake` and explains each tool's role.
  - **Lint RTL (`--Wall`):** Runs `verilator_bin --lint-only --Wall --sv` with a plain-English summary.
  - **Run Formal (`sby`):** Runs SymbiYosys `.sby` proofs and explains whether assertions passed or a counterexample trace was produced.
  - **Open Last Trace:** Opens the newest `.vcd`/`.fst` waveform in GTKWave.
  - **How Tools Work:** Prints a concise 1-minute guide to RTL, Lint, Simulation, Formal Verification, Synthesis/P&R, and Waveforms.
- **CLI Flag:** Run `OSS-CAD-Launcher.exe --check` from any terminal to run the 6-tool self-check headless.

## Reusable `fpga_ui` Library

The `ui/` directory builds as a standalone static library (`libfpga_ui.a`) with zero third-party dependencies beyond standard Win32 (`dwmapi`, `gdi32`, `user32`, `comctl32`, `ole32`, `uuid`):
- `ui/theme.hpp` — Dark engineering color palette and ClearType font helpers
- `ui/widget.hpp` — `Rect` geometry and `hstack` / `vstack` layout helpers
- `ui/controls.hpp` / `controls.cpp` — `Label`, `Button` (`Standard`, `Accent`, `Success`), `ComboBox`, `LogView`, `Card`, and `pick_folder` (`IFileOpenDialog`)
- `ui/window.hpp` / `window.cpp` — DWM dark title bar, owner-drawn controls, and click/selection callbacks

## Building from Source

Requires **CMake >= 3.20** and **MinGW-w64 GCC (C++20)**:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 4
```

The statically linked `OSS-CAD-Launcher.exe` is output to the parent directory (or `build/` if configured separately).
