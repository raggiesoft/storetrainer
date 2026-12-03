# Classic StoreFile Upgrades & Save-Game Backup Insurance

StoreTrainer 2.0 protects both your classic game library and your hard-earned saved games.

## Upgrading Classic `.STF` Profiles {#upgrading-classic-storefiles}

If you previously created game profiles in **StoreTrainer 1.0** or **StoreTrainer 1.1** (`Documents\My StoreFiles\*.stf`), bringing them into StoreTrainer 2.0 takes seconds:

1. Click **Upgrade .STF** (`Ctrl+U`) or choose **File → Upgrade Classic 1.0 / 1.1 StoreFiles (.STF)...**.
2. Confirm your classic `My StoreFiles` folder and review the discovered `.stf` profiles.
3. Click **Upgrade All into Modern Library**. StoreTrainer creates rich `.stfx` profiles inside `Documents\StoreFiles\` while leaving your original `.stf` files **100% untouched** on disk!

You can also double-click or drag-and-drop any `.stf` file directly onto StoreTrainer 2.0.

## Unpacking Downloaded Trainer `.ZIP` Archives

Many classic trainers arrive inside `.zip` archives alongside `.nfo` or `file_id.diz` readme sheets:

- Click **Unpack .ZIP** (or drop a `.zip` file onto the window).
- Choose whether to unpack cleanly into `Documents\StoreFiles\Trainers\` or **directly into your game's folder** (for older trainers that expect to sit beside the game executable; Windows will ask for administrator permission only if your game is installed inside a protected `Program Files` folder).

## Save-Game Backup Insurance {#save-game-backup-insurance}

Experimenting with game trainers should never put a 40-hour campaign save at risk:

1. In **Section 3 (Launch Sequence & Save-Game Backup Insurance)**, click **Folder...** to select your game's saved-games folder.
2. Check **Back Up Saves Before Play**. Every time you click **Play with Trainer**, StoreTrainer automatically saves a dated `.zip` backup snapshot before starting the trainer (keeping your newest snapshots neatly rotated).
3. Click **Backups...** anytime to create a manual snapshot or **Restore** any previous save backup with a single click!
