# RaggieSoft StoreTrainer — Multi-Generation Desktop Repository (`v1.0` Pre-AI Archive • `v1.1` Retro VB6 SP6 • `v2.0` Static `/MT` Win32 C++20 + StoreScript)

[![License: MIT](https://img.shields.io/badge/Code_License-MIT-0ea5e9.svg)](./LICENSE)
[![Website](https://img.shields.io/badge/Portal-storetrainer.raggiesoft.com-10b981.svg)](https://storetrainer.raggiesoft.com)

**RaggieSoft StoreTrainer** is a Windows desktop utility created by **Michael P. Ragsdale** to organize and launch classic and modern PC games alongside their companion **game trainers**, `.zip` trainer archives, **StoreScript (`use storescript;`)** save-game patchers, rolling save backups, and floating shortcut cheat cards.

## The 1998 Visual Basic 6.0 Origin Story

Back in **1998**, StoreTrainer was the very first application Michael P. Ragsdale ever started building in **Microsoft Visual Basic 6.0**. Although that original 1998 source code was lost long ago, **Version 1.0 (`2018–2020`)** was reconstructed by hand from memory in Visual Basic 6.0 inside a Windows 2000 Professional SP4 virtual machine before modern AI tools existed.

This repository preserves that **untouched pre-AI `v1.0` codebase** side-by-side with **StoreTrainer `v1.1`** (compiled natively with Visual Basic 6.0 Enterprise SP6 + ANSI NSIS `InstallSpiderUI` for genuine **Windows 95 `4.0.950`** compatibility) and **StoreTrainer `v2.0`** (engineered in **100% zero-dependency static `/MT` Win32 C++20** for `x64` & `ARM64`).

---

## Repository Layout Across Three Generations

| Directory / Ref | Generation | Stack & Installer | Target OS Range |
| :--- | :--- | :--- | :--- |
| **[`archive/pre-ai-vb6/`](./archive/pre-ai-vb6/)**<br>*(Tag `v1.0.0-pre-ai` & branch `archive/pre-ai-2018-2022`)* | **StoreTrainer 1.0 (Frozen Pre-AI Record)** | Visual Basic 6.0 (`TStore.vbp`), Win32 APIs, NSIS Wizard95 (`ISUI.nsh`), plus the untouched May 15, 2022 VS .NET 2003 `_UpgradeReport.htm` artifact | Historical Archive (`2018–2022`, reconstructing the lost `1998` original) |
| **[`vb6-v1.1/`](./vb6-v1.1/)** | **StoreTrainer 1.1 (Classic Retro Edition)** | Visual Basic 6.0 SP6 (`TStore.exe`, `PE Subsystem 4.0`) + ANSI NSIS 3 (`Unicode false` + `InstallSpiderUI` + `!uninstfinalize` Azure Artifact Signing) | **Windows 95 (`4.0.950`), 98, ME, NT 4.0 SP3+, 2000 SP4, XP, Vista, 7, 8.1, 10 & 11** |
| **[`cpp-v2.0/`](./cpp-v2.0/)** | **StoreTrainer 2.0 (Modern Native Desktop Edition)** | Zero-Dependency Static `/MT` Win32 C++20 (`StoreTrainer.exe`, `x64` & `ARM64`) + Embedded **RaggieScript (`use storescript;`)** + **RaggieSoft Help Studio** (`F1`) + **RaggieSoft Installer Studio** (`storetrainer-setup.rssc` MSI) | **Windows 10 & Windows 11 (`x64` & `ARM64`)** |

---

## Architectural Highlights

### 1. Frozen Pre-AI Provenance (`archive/pre-ai-vb6/` & `v1.0.0-pre-ai`)
- Rebuilt by hand from 1998 memory in **Visual Basic 6.0** inside a **Windows 2000 Professional SP4** VM (`2018–2020`).
- Includes [`archive/ARCHIVE-PROVENANCE.md`](./archive/ARCHIVE-PROVENANCE.md) documenting `DetectOSBits.bas` dynamic `GetProcAddress` probing for `IsWow64Process` and the May 15, 2022 Visual Studio .NET 2003 `_UpgradeReport.htm` museum artifact.

### 2. StoreTrainer v1.1 — Authentic VB6 SP6 + Windows 95 ANSI NSIS (`vb6-v1.1/`)
- **Word 97 ↔ Word 2000 `.stf` Forward & Backward Compatibility (`STF.Version=1.0`)**: Keeps `STF.Version=1.0` inside `My Documents\My StoreFiles\*.stf` so profiles saved in `v1.1` open cleanly in `v1.0` while adding `LaunchDelay` (`0–30s`) and `File -> Recent` history.
- **Unassisted Play & Full Explorer Verbs (`/l`, `/g`, `/e`)**: Adds **"Play Game Only"** (`Ctrl+G` and `/g "<file>.stf"`), `/l "<file>.stf"`, and `/e "<file>.stf"` alongside `Help -> Check for Updates...` (auto-disabled on vintage offline OSes).
- **Signed `PE Subsystem 4.0` Binary & Signed NSIS Uninstaller**: Compiled via `VB6.EXE /make` and ANSI `makensis.exe` (`InstallSpiderUI`), stamping `TStore.exe`, `uninstall.exe` (`!uninstfinalize`), `tssetup110.exe`, and `tspatch110.exe` with Azure Artifact Signing while preserving `PE Subsystem 4.0` for Windows 95 (`4.0.950`).

### 3. StoreTrainer v2.0 — Zero-Dependency Static `/MT` Win32 C++20 (`cpp-v2.0/`)
- **Two-Column Library View + Classic 1998 Compact Mode (`Ctrl+M`)**: Switch instantly between the searchable Two-Column Library View and a nostalgic single-window **Classic 1998 Compact Mode** layout, with Adaptive Light/Dark + High-Contrast themes and Per-Monitor V2 DPI scaling.
- **3-Step Classic `.stf` Upgrade Wizard -> `.stfx` JSON**: Non-destructively imports `My StoreFiles\*.stf` INI profiles into `Documents\StoreFiles\*.stfx` while leaving original `.stf` files byte-for-byte untouched.
- **Embedded StoreScript (`use storescript;`) Save-Game Patcher**: Validates, unit-tests (`raggiescript test`), and runs sandboxed `.rssc` save-game patchers (blocking process/network access via `RSW702`) with automatic `.storetrainer.bak` backups.
- **Trainer `.ZIP` UAC Unpacker, Pre-Launch Save Backups, CP437 `.NFO` Viewer & Cheat Card**: Built-in Zip-Slip-guarded `.zip` extractor (`--elevated-copy` UAC handoff for `Program Files`), rolling `.zip` save-game backups ("Trainer Insurance"), IBM PC `CP437` `.NFO` ASCII art decoder with automatic shortcut-key extraction, Always-On-Top Floating Cheat Card, CPU Core Affinity Limiter (`1`/`2` cores), and offline `F1` Help compiled with **RaggieSoft Help Studio** (`help/storetrainer-help.rshp`).
- **Office 97 -> Office 2000 Silent Upgrade Architecture (`installer-prep/storetrainer-setup.rssc`)**: Assimilates classic 32-bit `v1.0`/`v1.1` installations silently inside the MSI transaction (`MsiSetExternalUIRecord` in `SetupWizard.exe`, with automatic LIFO rollback journal) without running NSIS `uninstall.exe` or touching shared `SysWOW64` VB6 DLLs or user StoreFiles.

---

## Licensing & Fictitious Entities Notice

- **Source Code License**: Released under the **[MIT License](./LICENSE)**.
- **Documentation & Visual Assets**: Licensed under **[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)**.
- **Fictitious Persons & Entities Disclaimer**: While **RaggieSoft StoreTrainer** is a real-world desktop utility authored by **Michael P. Ragsdale**, all narrative characters, bands, biographies, universities (including *Commonwealth Polytechnic Institute / CPI*, *Virginia Dominion University / VDU*, *The Forgers*, and *The Crucible*), corporations (including *OmniCorp*, *Apex Records*, *Prairie Coachworks*, and *Sainte-Claire*), transit agencies (*Blue Ridge Transit*, *CVTA*), in-universe legal filings, and any entity with **LLC**, **Trust**, or **Holdings** in its name across the wider RaggieSoft creative network are works of fiction. Any resemblance to actual persons (living or dead), businesses, institutions, or events is purely coincidental.
