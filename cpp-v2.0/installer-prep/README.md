# StoreTrainer v2.0.0 — RaggieSoft Installer Studio Handoff Guide

When **RaggieSoft Installer Studio `v1.0.0`** finishes building in its parallel session, StoreTrainer `v2.0.0` is **100% pre-built, self-tested (`21/21`), and Azure-Artifact-Signed** inside `desktop-apps/storetrainer/cpp-v2.0/build/INSTALLDIR/Release/{arm64,x64}/`!

## 1. Office 97 -> Office 2000 Silent Assimilation Custom Action (`storetrainer-setup.rssc`)
- File: [`storetrainer-setup.rssc`](./storetrainer-setup.rssc) (verified via `raggiescript.exe check` & `raggiescript.exe test`).
- Implements two MSI Custom Actions compiled into `RsscMsiCa.dll` (`Engine = raggiescript-msi` — using `MsiSetExternalUIRecord` inside `SetupWizard.exe`, **never** broken `MsiEmbeddedUI`!):
  1. **`detectClassicStoreTrainer1x()`** (`Execute = immediate`, `Before = CostFinalize`): Probes `HKLM\Software\WOW6432Node\RaggieSoft\StoreTrainer` (`Installation Folder`, `Product Version`) and populates `CLASSIC_ST1X_FOUND`, `CLASSIC_ST1X_DIR`, and `CLASSIC_ST1X_VER`.
  2. **`assimilateClassicStoreTrainer1x()`** (`Execute = deferred`, `Impersonate = no`, `After = InstallFiles`, `Condition = CLASSIC_ST1X_FOUND="1" AND NOT Installed`): Modeled directly after Microsoft Office 2000's `DATA1.MSI` upgrading Office 97's ACME Setup—quietly removes `v1.x` private files (`TStore.exe`, `TStore.exe.manifest`, `TStore.ini`, `README.txt`, `LICENSE.rtf`, `uninstall.exe`, `Source\`), classic Start Menu `.lnk`, and 32-bit `Uninstall` Registry keys with automatic LIFO `.rsw-rollback.jnl` rollback if canceled, while leaving shared `SysWOW64` VB6/OCX runtimes and `Documents\My StoreFiles\*.stf` **100% untouched**!

## 2. Updates to Apply in `desktop-apps/installer-studio/projects/apps/storetrainer/storetrainer.rsip`
1. Update `ProductVersion = 2.0.0` and point `SourceDir` to `desktop-apps/storetrainer/cpp-v2.0/build/INSTALLDIR/Release/$(Platform)`.
2. **Remove `[Prerequisite.DotNet10]`**: StoreTrainer `v2.0.0` is now 100% zero-dependency static `/MT` Win32 C++20 (`0` `.NET` or `VCRUNTIME` dependencies!).
3. **Replace any `Sparkle` billboard glyph** (`[Billboard.ClassicImport]`) with `Glyph = Folder` (`RSG` zero-sparkle compliance).
4. Wire `ScriptFile = ../../../../storetrainer/cpp-v2.0/installer-prep/storetrainer-setup.rssc` and include `HelpModules\raggiesoft.storetrainer\*`, `HelpViewer\RaggieSoftHelp.exe`, and `Samples\StoreScripts\*.rssc`.
5. Support both standard Windows 11 FluentMica (`SetupWizard.exe`) and classic `#008080` ACME `fullscreenteal` / `win95_classic` nostalgia wizard themes, plus standard `MSI.DLL` Major Upgrade (`UpgradeCode`), Minor Upgrade, and Small Update servicing for all future `v2.x+` releases!
