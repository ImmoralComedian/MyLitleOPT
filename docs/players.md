# Player guide · 183.0

[Overview](../README.md) · [File verification](verify.md) · [Mod list](compatibility.md) · [Installation details](security.md)

## First launch

1. [Subscribe on Steam](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324). Enable MyLitleOPT in the Paradox Launcher and place it last.
2. Select **Show in folder** for the mod. Keep that folder open and close Stellaris and the launcher.
3. [Check the download](verify.md) before running code. Run **Install.cmd** from the Workshop folder and confirm the game path. High priority is optional.
4. Launch through Steam. The main menu or the Optimization tab should show `(+MLOPT)` on a compatible native launch. The star in `(+MLOPT*)` confirms the process and main thread priority boost at startup.

Use a copy of your single-player campaign. A first installation by itself does not require the recovery command. Use Light before loading a save if you want to keep individual populations. Multiplayer, cross-platform determinism and achievements have not been verified.

## Choosing a preset

In **Settings → Optimization**, hover over a component name for its effects. Choose **Details** for individual options, then **Apply**. Restart the game when the tab requests it. Green means selected. Dependencies, DLC and game files determine what actually runs.

- **Light** leaves normal schedules in place and retains recovery support. Switching to Light cannot undo earlier population conversion.
- **Standard** is the initial preset. It stores eligible AI populations as a template on each colony. The AI aims for 60% habitability, can be limited to a single habitat and reviews ship orders once a year. In single player, eight AI resource shortage situations and their default events are disabled. Expenses still apply. You can turn this option off under Economy and restart.
- **Hard** selects all compatible options. Eligible AI battles may resolve instantly. Some AI decisions can rely on estimates up to 180 days old. Certain bonuses and penalties can lag by up to 90 days for the player and AI. Physical mining stations remain in play.

**My presets** has three slots. Save or Replace records your current selection, including unapplied edits. Load previews it. Keep `mylitleopt_playset.json`, `mylitleopt_presets.json` and their previous copies in your Stellaris documents folder across updates. If another mod replaces the settings window, use **Settings.cmd** while the game is closed.

## Updating and troubleshooting

Steam downloads updates. At the next ordinary launch the installed loader can apply a compatible package. For a manual update, close Stellaris and the launcher and run **Install.cmd** again. **Repair.cmd** repairs the installed program files. **Check.cmd** reads the package, installation and launcher path without starting Stellaris. [What each program does](security.md).

- **Missing tab or marker.** Check `mylitleopt_compatibility.json` under `Documents/Paradox Interactive/Stellaris`. Inspect `playset166.providers183`, `disabled` and `population_supported`. A conflicting menu can hide the marker independently of the settings tab. [ZIP limitations and mod compatibility](compatibility.md).
- **Data only.** Only eligible game data changes are available. Native optimization, the settings tab, version marker and population recovery are unavailable. A separate disabled prompt can offer to start without MyLitleOPT.
- **Population warning.** If the campaign has unrecovered groups or you do not know its history, choose **No**. Restore the compatible game, mod and playset first. Only proceed with a new, unconverted or successfully recovered save.
- **Checksum Patcher.** One reviewed 4.6.2 executable can display `(+ Checksum Patcher)` after the mod marker. It retains normal combat and skips two dependent Paragon and Shroud event changes. A version number alone cannot confirm compatibility. MyLitleOPT does not install the patcher.

[Report a problem](https://github.com/ImmoralComedian/MyLitleOPT/issues/new/choose) with your game version, mod version, preset, load order and redacted error text. Keep your executable, private paths and account details off public issues.

## Save recovery

**Do this for every converted campaign you intend to keep.** Preserve your existing files.

1. With a compatible version of MyLitleOPT still enabled, load the campaign as a regular empire.
2. Run `event mlopt122_recovery.1` in the Stellaris console.
3. Wait for the success message. If recovery fails or the command is unavailable, keep the compatible mod and your original save.
4. Save the recovered campaign to a **new file**. Repeat for other campaigns before removing the mod.
5. Exit the game and launcher. Run `Uninstall.cmd` from the complete Workshop package before unsubscribing.

Recovery permanently turns off the simplified economy in the recovered campaign. Older files remain converted. Repair and uninstall operate on program files and cannot restore populations. Ironman and other modes without console access require keeping compatible recovery support. [Original recovery note in English and Russian](../workshop/RECOVERY_122_RU_EN.txt)
