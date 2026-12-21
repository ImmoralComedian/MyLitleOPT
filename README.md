# MyLitleOPT · Stellaris late-game performance

[Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324) · [Русский](docs/ru.md) · [简体中文](docs/zh-CN.md) · [Check your download](docs/verify.md) · [Report a problem](https://github.com/ImmoralComedian/MyLitleOPT/issues/new/choose)

**Windows x64 · Stellaris 4.6.2 (9281) · Single-player · Workshop version 165.3**

MyLitleOPT targets the time it takes a crowded galaxy to advance a day. It reuses calculations, schedules some AI decisions less often and stores the population of eligible AI colonies in a compact form. These changes can affect economic balance, fleet behavior and the contents of saves.

> [!IMPORTANT]
> Try it on a separate save with console access. Keep your original. **Restore converted populations before disabling or uninstalling the mod.** [Recovery instructions](docs/players.md#save-recovery)

## Playing with other mods?

Check the [mod compatibility list](docs/compatibility.md) for Workshop links, version-specific fixes, known skips and required combinations. The list also covers development builds.

## Is it for your campaign?

| What changes | What you might notice |
| --- | --- |
| The simulation reuses economic estimates and groups some fleet and job calculations. | The AI can react to a new bonus later. |
| Some AI decisions run on a calendar. | Shipyard plans can take a year to change. |
| Eligible AI colonies store population as a template. | Taking ownership restores population groups. Older converted saves still need compatible recovery support. |
| The mod also changes AI colonization, naval capacity and diplomacy. | Campaigns can play out differently even with the same starting galaxy. |

The 19 additional defaults in 165.3 apply when MyLitleOPT is the only active mod and its compatibility checks pass. Other features have their own checks. [Gameplay, mod lists and installation](docs/players.md)

## Before you run anything

The Steam download includes an installer, a private Python runtime and native Windows libraries. The installer changes the launch entry in `launcher-settings.json` and saves the previous setting. Raising process priority is optional. The runtime uses Frida to change how the running game executes selected calculations.

| Inspect | Start here |
| --- | --- |
| Installer and rollback | [Install.cmd](workshop/Install.cmd) · [Maintenance.cs](workshop/source/Maintenance.cs) · [Uninstall.cmd](workshop/Uninstall.cmd) |
| Launcher and updates | [GameEntry.cs](workshop/source/GameEntry.cs) · [launch_game.py](workshop/payload/runtime/launch_game.py) · [auto_update.py](workshop/payload/runtime/auto_update.py) |
| Native changes | [Startup](workshop/payload/runtime/worker_start460.py) · [C sources](workshop/source/native) · [Adapters](workshop/payload/runtime/adapters) |
| Optional priority | [Windows helper](workshop/source/priority_helper.c) · [Preference handling](workshop/payload/runtime/priority_preference.py) |
| Game versions and saves | [Compatibility policy](workshop/source/COMPATIBILITY_POLICY.md) · [Recovery event](workshop/payload/runtime/data/events/mlopt122_recovery.txt) |

**Install from [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324).** This repository is a review copy. It contains [245 files mirrored from the subscription](checksums/source-165.3.sha256) and [hashes for all 464 files](checksums/workshop-165.3.sha256). The GitHub archive contains no installer executable, DLLs or bundled Python environment. The command files are here to read. Run them only from the complete, verified Workshop download.

## What has been tested?

The 165.3 functional check covered 370 days as an observer and 35 days as a player. That check established which features ran. Speed measurements from earlier versions are listed separately in [test results and limitations](docs/tests.md).

The new preset interface is in development. The planned comparison covers an unmodified game, Light, Standard and Hard. There are no timings for those presets here yet.

## Project

Maintained by [ImmoralComedian](https://github.com/ImmoralComedian). Development and documentation include assistance from OpenAI Codex (GPT-6). This is an independent community project. See [source coverage and third-party credits](docs/verify.md#source-coverage) for the scope of this publication.
