# What runs on your PC · 183.0

[Overview](../README.md) · [Check files without running the mod](verify.md) · [Player guide](players.md)

If your security software reports a detection, **leave the file blocked**. Before launching anything, check the exact file and SHA-256 against the [Steam inventory](../checksums/workshop-183.0.sha256). A match cannot settle whether a detection is correct.

## Setup and launch

| When | What happens | Review |
| --- | --- | --- |
| Install | Setup writes to the game's MyLitleOPT folder and records the previous launch configuration. It changes the launch route in `launcher-settings.json`. | [Entry point](../workshop/Install.cmd) · [Setup](../workshop/source/Maintenance.cs) |
| Optional priority | High priority can request administrator permission to change a Windows setting for Stellaris. A helper can raise the priority of the main thread. You can decline this option. | [Helper](../workshop/source/priority_helper.c) · [Preferences](../workshop/payload/runtime/priority_preference.py) |
| Start through Steam | The installed launcher checks the local package. A compatible update can replace installed files. | [Launcher](../workshop/source/GameEntry.cs) · [Update code](../workshop/payload/runtime/auto_update.py) |
| Native optimization | A private Python environment uses Frida and native libraries to change code execution inside the running game. This can attract security alerts. The mod leaves the game executable on disk in place. | [Game startup](../workshop/payload/runtime/launch_game.py) · [Native code](../workshop/source/native) |
| Data changes | The loader prepares temporary files and redirects the mod descriptor. It restores the descriptor on normal exit. In Data only mode, native optimization and recovery are unavailable. | [Data changes](../workshop/payload/runtime/content.py) · [Data only](../workshop/payload/runtime/portable177.py) |
| Archive checks | The loader reads selected files in memory from supported ZIP archives in the playset. It checks paths, sizes, headers and the CRC of files it reads. | [ZIP reader](../workshop/payload/runtime/ui_compat/archive183.py) |

Configuration, presets and diagnostic reports live in your Stellaris documents folder. Compatibility checks do not scan save files. Some gameplay options can permanently change campaign data. [Recover populations before removing the mod](players.md#save-recovery).

## Reporting a detection

Please share the product name, exact detection name, affected filename, SHA-256, mod version and whether it happened during download, setup or launch. Remove your Windows username and other identifiers. Do not send the flagged executable, a save or a memory dump. [Send a private text report](https://forms.gle/pBBewGg4QRmTagWj8) or [open a public issue](https://github.com/ImmoralComedian/MyLitleOPT/issues/new/choose) for a non-sensitive report.

The public snapshot omits binaries and some integration files. There is no independent security audit or reproducible build claimed here.
