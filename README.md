# MyLitleOPT · Stellaris optimization

[Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324) · [Русский](docs/ru.md) · [简体中文](docs/zh-CN.md) · [Compatibility](docs/compatibility.md) · [Check your files](docs/verify.md) · [Report a problem](https://github.com/ImmoralComedian/MyLitleOPT/issues/new/choose)

**Workshop 183.0 · Windows x64 · Stellaris 4.6.2 · Single-player**

MyLitleOPT aims to shorten the wait between days in crowded galaxies. It reuses calculations, schedules some AI decisions less often and can group AI populations by colony. You choose how far to go in **Settings → Optimization**, both in the main menu and during a campaign.

| Preset | What changes |
| --- | --- |
| Light | Keeps normal AI schedules and individual population groups. Start here if you want to keep the rules close to vanilla. |
| Standard · default | Groups eligible AI populations, limits new AI habitats and spaces out ship orders and colony planning. AI empires still spend resources but skip eight shortage situations and their default events. |
| Hard | Selects all compatible options. These can give the AI broader visibility, resolve eligible AI battles instantly and use older estimates for some decisions. |

> [!IMPORTANT]
> Standard and Hard can change the population data in your save. Keep your original and try a copy first. [Recover each converted campaign](docs/players.md#save-recovery) before removing the mod. Without console access, choose Light before loading a fresh save.

## What's in 183.0

A compatible mod in a stored or deflated ZIP can now pass the same checks as a folder. The loader reports which providers it could not verify and keeps independent components available. **Old BZIP2 archives are still unsupported.** See the [Animated Raptor Portraits warning](docs/compatibility.md#raptors) before troubleshooting that playset.

[Installation and settings](docs/players.md) · [What was tested](docs/tests.md) · [What runs on your PC](docs/security.md)

## Before installing

Download the mod through Steam. The installer changes the Paradox launch path and installs a private Python runtime, Frida and native Windows libraries. On compatible launches the mod changes functions inside the running game. High priority is optional and may request administrator permission.

This repository mirrors **318 selected files** for review. The [full inventory](checksums/workshop-183.0.sha256) covers all 539 files downloaded from Steam. The GitHub archive cannot install or rebuild the complete mod. Matching hashes establish file identity. They cannot establish that software is safe.

| Review | Source |
| --- | --- |
| Setup and removal | [Install.cmd](workshop/Install.cmd) · [Maintenance.cs](workshop/source/Maintenance.cs) · [Uninstall.cmd](workshop/Uninstall.cmd) |
| Launcher and updates | [GameEntry.cs](workshop/source/GameEntry.cs) · [launch_game.py](workshop/payload/runtime/launch_game.py) · [UpdateRunner.cs](workshop/source/UpdateRunner.cs) |
| Runtime | [Native sources](workshop/source/native) · [Adapters](workshop/payload/runtime/adapters) · [Compatibility policy](workshop/source/COMPATIBILITY_POLICY.md) |
| Archived mods | [ZIP reader](workshop/payload/runtime/ui_compat/archive183.py) · [Playset checks](workshop/payload/runtime/ui_compat/selection.py) |

Maintained by [ImmoralComedian](https://github.com/ImmoralComedian) with development and documentation assistance from OpenAI Codex. [Source coverage and credits](docs/verify.md#source-coverage)
