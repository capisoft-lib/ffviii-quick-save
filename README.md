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
| Field, world map, in-game menu | Saves progress and the return position to disk. | Loads the disk save directly. |
| Battle | Saves combat state, including HP and ATB, for the current battle. | Restores that checkpoint or returns to the disk save if there is no checkpoint for this battle. |
| Triple Triad | Saves card selection or the current board for this match. | Restores that checkpoint or returns to the disk save if there is no checkpoint for this match. |
| Transition or video | Waits for a supported state. | Waits until the game can reload. |
| Title screen | | Loads the disk save. |

When looking for an encounter, press **F5 before it starts**. Then use **F9 as soon as the enemies or cards appear** to return to the saved location.

Checkpoints made during a battle or match expire when you leave that encounter or close the game. Your last disk save remains available. Reloading discards progress since the selected checkpoint without a confirmation step. A request held during a transition expires after 60 seconds. The window title displays the result, and F5 plays the save confirmation sound.

Loading from disk rebuilds the scene and runs its entry scripts. Dialogue or animations can replay. Tests cover field, world map on foot, the menu, ordinary battles and Triple Triad. Coverage of vehicles, cutscenes, summons and unusual scripted battles is limited.

## Save files

The mod uses a separate directory at `%LOCALAPPDATA%\FFVIIIQuickSave`. Set `FF8_QUICKSAVE_DIR` before launch to use a different directory for a profile or test.

| File | Purpose |
| --- | --- |
| `quick.ff8qs` | Latest disk save |
| `previous.ff8qs` | Previous validated save, used if the latest file is missing or damaged |
| `QuickSave.log` | Mod initialization and hotkey results |

Quicksaves use their own files. F5 leaves your regular FFVIII saves untouched.

### FFNx extended inventory

Version 1.11 supports **AddMoreItems** in FFNx 1.25.2.0. Disk quicksaves store all 255 item slots, including quantities and slot order. Battle checkpoints also capture the active battle item list and pending selections. Triple Triad checkpoints include the extended inventory alongside the match state. Reload with the same item definitions and profile you used to save.

This compatibility covers FFNx's AddMoreItems data. With FFNx 1.25.2.0, use the original 4:3 aspect ratio for AddMoreItems to avoid the [FFNx title-screen crash fixed upstream](https://github.com/julianxhokaxhiu/FFNx/pull/1143).

Older quicksaves still load. With AddMoreItems active, F9 imports the original 198 slots from those files and starts with an empty extension. F9 shows a notice when it imports such a save. To restore items missing from an older quicksave, load a regular save that contains them and make a fresh quicksave with F5. If an extended quicksave is loaded while the extension is inactive or its layout is unrecognized, F9 leaves the running game and the quicksave intact.

## Build and tests

Run `./build.ps1 -Tests` in PowerShell 7 with the Visual Studio C++ x86 tools and Junction VIII installed. Pass `-Junction` if Junction VIII is in a custom installation folder. The script builds the DLL, creates the package in `dist` with AppWrapper and checks both archive entries against their inputs.

Unit tests cover file integrity, backup recovery, and temporary checkpoint replacement and expiry. In-game verification used simulated key presses and engine state checks in an isolated copy of the game.

Technical references include [FFNx 1.25.2](https://github.com/julianxhokaxhiu/FFNx/tree/1.25.2), the [FFVIII PC main loop](https://hobbitdur.github.io/FF8ModdingWiki/technical-reference/main/engine-startup-and-main-loop/), and the [save format](https://hobbitdur.github.io/FF8ModdingWiki/technical-reference/main/save-system/).
