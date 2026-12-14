# FFVIII Quick Save

Quick save and reload for Final Fantasy VIII on Windows, by **Capitaine**. Save with **F5** and reload directly with **F9**.

## Installation

1. Download `FFVIII Quick Save.iroj` from the [latest release](https://github.com/capisoft-lib/ffviii-quick-save/releases/latest).
2. Import the package into Junction VIII and enable **FFVIII Quick Save**. Junction VIII asks for approval to load the native DLL.
3. Launch the game from Junction VIII.

Tested with the Steam Remastered setup using **Junction VIII 1.5.1** and **FFNx 1.25.2.0**. The mod requires the **FF8 1.2 US Nvidia executable** used by that setup. It checks the executable SHA-256 and disables itself if the build differs. The supported hash is `1725E9F4C3027BF7B3BB08DAE012C197C1E19EA20CAABB4539AD3DF224F0A601`.

## How to use

| Where | F5 | F9 |
| --- | --- | --- |
| Field, world map, in-game menu | Saves progress and the return position to the general quicksave. | Loads the general quicksave directly. |
| Battle | Saves combat state, including HP and ATB, for the current battle. | Restores that checkpoint or loads the general quicksave. |
| Triple Triad | Saves card selection or the current board for this match. | Restores that checkpoint or loads the general quicksave. |
| Transition or video | Waits for a supported state. | Waits until the game can reload. |
| Title screen | | Loads the general quicksave, if available. |

When looking for an encounter, press **F5 before it starts**. Then use **F9 as soon as the enemies or cards appear** to return to the saved location.

Checkpoints made during a battle or match expire when you leave that encounter or close the game. The general quicksave lasts until you close the game unless you enable disk storage. Reloading discards progress since the selected checkpoint without a confirmation step. A request held during a transition expires after 60 seconds. The window title displays the result, and F5 plays the save confirmation sound.

Loading the general quicksave rebuilds the scene and runs its entry scripts. Dialogue or animations can replay. Tests cover field, world map on foot, the menu, ordinary battles and Triple Triad. Coverage of vehicles, cutscenes, summons and unusual scripted battles is limited.

## Optional disk storage

Starting with 1.12, all quicksaves stay in memory by default and the mod creates no files. To keep the general quicksave after restarting the game, quit Junction VIII and start it from PowerShell with a dedicated absolute path. Choose a different folder for each profile or item configuration you want to keep separate.

```powershell
$env:FF8_QUICKSAVE_DIR = 'D:\FFVIII-Quicksaves\MyProfile'
& "$env:LOCALAPPDATA\Programs\Junction VIII\Junction VIII.exe"
```

The folder's parent must already exist. F5 creates the selected folder if needed. To use your previous disk quicksaves, set `FF8_QUICKSAVE_DIR` to `"$env:LOCALAPPDATA\FFVIIIQuickSave"` in PowerShell. The mod uses its own files in the chosen folder and leaves regular FFVIII saves untouched.

| File | Purpose |
| --- | --- |
| `quick.ff8qs` | Latest disk save |
| `previous.ff8qs` | Previous validated save, used if the latest file is missing or damaged |
| `QuickSave.log` | Mod initialization and hotkey results |

## Compatibility limits

- **Cronos Demo** is incompatible. The manifest declares a conflict so Junction VIII blocks using both mods together. For manual installations, disable Quick Save before playing Cronos.
- **Extended GF abilities** stored outside the native savemap, such as AddMoreAbility's learned IDs 128 and above, are unsupported. Quick Save refuses F5 and F9 if it detects a changed GF ability layout.
- **Other save extensions and gameplay overhauls** may keep data outside the captured state. Use Quick Save only with a setup you have verified. Switching profiles or changing item and ability definitions between save and load is unsupported.

**AddMoreItems** in FFNx 1.25.2.0 is supported. Quicksaves store all 255 item slots, including quantities and slot order. Battle checkpoints also capture the active battle item list and pending selections. With FFNx 1.25.2.0, use 4:3 for AddMoreItems to avoid the [FFNx title-screen crash fixed upstream](https://github.com/julianxhokaxhiu/FFNx/pull/1143).

Older quicksaves still load. With AddMoreItems active, F9 imports the original 198 slots from those files and starts with an empty extension. F9 shows a notice when it imports such a save. To restore items missing from an older quicksave, load a regular save that contains them and make a fresh quicksave with F5. If an extended quicksave is loaded while the extension is inactive or its layout is unrecognized, F9 leaves the running game and the quicksave intact.

## Build and tests

Run `./build.ps1 -Tests` in PowerShell 7 with the Visual Studio C++ x86 tools and Junction VIII installed. Pass `-Junction` if Junction VIII is in a custom installation folder. The script builds the DLL, creates the package in `dist` with AppWrapper and checks both archive entries against their inputs.

Unit tests cover file integrity, backup recovery, and temporary checkpoint replacement and expiry. In-game verification used simulated key presses and engine state checks in an isolated copy of the game.

Technical references include [FFNx 1.25.2](https://github.com/julianxhokaxhiu/FFNx/tree/1.25.2), the [FFVIII PC main loop](https://hobbitdur.github.io/FF8ModdingWiki/technical-reference/main/engine-startup-and-main-loop/), and the [save format](https://hobbitdur.github.io/FF8ModdingWiki/technical-reference/main/save-system/).
