# Player guide · 165.3

[Overview](../README.md) · [Verify the download](verify.md) · [Test results](tests.md)

## Choosing a campaign

Use the Steam Windows x64 build of Stellaris 4.6.2 (9281) in single-player. Keep a separate save from before installation. If you need a guaranteed way back using a console command, choose a campaign with console access. Multiplayer, cross-platform determinism and achievements have no certification here.

### Changes that can affect your decisions

- **Population.** The mod stores the composition of eligible AI colonies in the save. A service group remains. When a human takes control, the recovery code restores the groups. Budget for recovery before removing the mod.
- **Economy.** For 12 resources across 23 eligible AI production groups, the additional annual option credits twelve monthly contributions in January. The following eleven months skip those contributions. Expenses continue. Storage limits and midyear changes can leave an empire short of resources.
- **Warfare.** Some AI fleet orders can wait up to six days. Eligible idle AI stations search for targets daily. An encounter can start up to nine simulation ticks later. Physical mining stations remain in the galaxy.
- **Balance.** Expansion rules set the AI habitability threshold to 60%. The base naval capacity multiplier is 0.5. Fleet strength has a lower coefficient in diplomatic weight. [Definitions](../workshop/payload/runtime/data/common/defines)
- **Information.** The mod gives AI empires broader visibility. Detection checks still apply to cloaked player fleets. Other changes include shortcuts for some AI-only battles.

### Mod lists

Put MyLitleOPT last in the playset. The extra 19 defaults in this version require a single-mod playset. Other compatible functions can still work with additional mods. Temporary compatibility changes depend on matching files. Check the local compatibility report after updates. Compatibility with another native accelerator is unverified. Test each one separately.

## First launch

1. [Subscribe on Steam](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324) and enable MyLitleOPT in the launcher.
2. Use **Show in folder** on the mod. Keep that folder open and close Stellaris and the launcher.
3. [Check the files](verify.md) in the subscription directory. Run `Install.cmd` there and confirm the game path.
4. You can decline the optional High priority request. Setup still needs permission to write to the game directory.
5. Launch through Steam. Look for `(+MLOPT)` in the main menu. An asterisk indicates priority boost. A `:partial` suffix means the loader disabled some components.

The installer puts its runtime under `Stellaris/MyLitleOPT`. It records the previous launcher configuration. The optional priority feature can change the Windows process priority setting for Stellaris and use a helper for the running game. Review [the installer](../workshop/source/Maintenance.cs) before agreeing.

## Updating and troubleshooting

Steam downloads the subscription update. On an ordinary launch with the mod enabled, the installed loader checks the local package and can apply a compatible update. If Steam restores the launcher or files are damaged, close the game and launcher, check the subscription and run `Repair.cmd`. Use `Install.cmd` again to revisit the optional priority choice.

Look under `Documents/Paradox Interactive/Stellaris` for `mylitleopt_runtime.json`, `mylitleopt_compatibility.json` and, after an update, `mylitleopt_update.json`. If compatibility support for a converted save is unavailable, stop and retain the compatible game and mod versions. Please remove local paths, account identifiers and private information from reports.

## Save recovery

**Do this for every converted campaign you intend to keep.** Preserve your existing files.

1. With a compatible version of MyLitleOPT still enabled, load the campaign as a regular empire.
2. Run `event mlopt122_recovery.1` in the Stellaris console.
3. Wait for the success message. If recovery fails or the command is unavailable, keep the compatible mod and your original save.
4. Save the recovered campaign to a **new file**. Repeat for other campaigns before removing the mod.
5. Exit the game and launcher. Run `Uninstall.cmd` from the complete Workshop package before unsubscribing.

Recovery permanently turns off the simplified economy in the recovered campaign. Older files remain converted. Repair and uninstall operate on program files and cannot restore populations. Ironman and other modes without console access require keeping compatible recovery support. [Original recovery note in English and Russian](../workshop/RECOVERY_122_RU_EN.txt)
