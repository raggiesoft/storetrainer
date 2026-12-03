# StoreScript Save-Game Patcher

Alongside traditional companion `.exe` trainers, **StoreTrainer 2.0** includes a built-in **StoreScript Save-Game Patcher** (`Ctrl+J`) for safely boosting campaign credits, party supplies, or career unlocks directly inside a saved game file.

## Built-In Safety Sandbox & Automatic Backups {#using-the-save-game-patcher}

Every StoreScript begins with `use storescript;`, which places the script inside StoreTrainer's **Save-File Safety Sandbox**:

- A StoreScript can **only** inspect and update the specific save file you pick—it is blocked from launching other programs, modifying system settings, or connecting to the internet.
- Whenever you click **Apply Save Patch**, StoreTrainer automatically saves a `.storetrainer.bak` backup copy right next to your save file before making any change.
- Built-in number clamping (`min` / `max`) and checksum recalculation keep modified save files within the ranges your game expects.

## Running a Save-Game Booster

1. Open **Play & Tools → Open StoreScript Save-Game Patcher...** (`Ctrl+J`) or click **Save Patcher...** on your game profile.
2. Click **Browse Script...** to pick a `.rssc` StoreScript (ready-to-explore sample scripts are included in StoreTrainer's `Samples\StoreScripts` folder!).
3. Click **Check & Run Self-Tests** anytime to verify the script's built-in test checks.
4. Click **Pick Save File...** to choose your saved game file, then click **Apply Save Patch (Auto-Backup)**.
