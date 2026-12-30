# Verify MyLitleOPT 183.0

[Overview](../README.md) · [Software behavior](security.md) · [All 539 Steam files](../checksums/workshop-183.0.sha256) · [318 mirrored files](../checksums/source-183.0.sha256)

The reference is the downloaded [Steam Workshop item 3845476324](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324), manifest `7689659283295564200`, updated 29 December 2026 UTC. Its 539 files total 189,189,688 bytes. Some bundled notes still say “Local test candidate”. The public source files preserve the original bytes.

| Identity | Value |
| --- | --- |
| Version in descriptor.mod | `183.0` |
| Build in mylitleopt.package.json | `6f1cf7cb68e1c9b7fdb0ebce68baa55e4bde0d067f481c8c4e0f82cc902701d7` |
| SHA-256 of workshop-183.0.sha256 | `4c03b5f25be727080b013de64a4e629ab135e4ed53466e46c1893b03c050adb5` |
| SHA-256 of source-183.0.sha256 | `e78fb10871db0316893b6545961f07cad53450e07a006444e7e585cb14312251` |

## Check before running anything

Open PowerShell in the downloaded Steam item folder. This command **only reads** the listed files.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath 'Install.cmd', 'MyLitleOPT-Setup.exe', 'payload/MyLitleOPT.exe'
```

| File | Expected SHA-256 |
| --- | --- |
| Install.cmd | `20fcec5a87bd8b254991e99a3f3a9b058ab1677fa3fd0253fc10c43d4fbc8364` |
| MyLitleOPT-Setup.exe | `e85e7aa414610ab4003007fad4dd3f5f1241577cf70a600e4980197b1928f6ab` |
| payload/MyLitleOPT.exe | `c4698ff49c884f8e8c9b3535a0632cf5085ac907c284fa6e139bcab4764fd0ff` |

Letter case in a hash does not matter. If a value differs, check your version and let Steam finish downloading before trying again. Leave unexpected files blocked. Compare any other file with the full inventory. **A match establishes file identity only.** It does not certify that a program is safe.

## Check the entire download

For an optional local check use a separate trusted Python 3.10+ and a checkout or extracted archive of the matching GitHub tag. In its root directory run the following commands, substituting your actual Steam Workshop path.

```powershell
py -3 -I -B tools/verify.py --workshop "D:\SteamLibrary\steamapps\workshop\content\281990\3845476324"
py -3 -I -B tools/verify.py --source
```

The first command compares all 539 original Steam files. The installed game directory has a different layout. The second checks the 318 mirrored files in this repository. The [checker](../tools/verify.py) uses the Python standard library, makes no network requests and refuses links inside the target folder. Exit codes are 0 for a match, 1 for differences and 2 for an incomplete check. Run `py -3 -I -B tools/test_verify.py` for the synthetic tests. The packaged **Check.cmd** is a separate tool that starts the setup executable in diagnostic mode.

## Source coverage

Files under [workshop/](../workshop) retain their Steam relative paths and original bytes. This includes the setup and launcher sources, update runner, priority helper, settings interface, ZIP reader, JavaScript adapters, selected runtime code and gameplay scripts. The [native index](../workshop/source/native/index.json) maps 54 C files to 53 distinct DLL names. Compiled DLL hashes appear in [edition.json](../workshop/payload/runtime/edition.json). The [runtime manifest](../workshop/release.json) lists 368 payload files.

The mirror omits executable binaries, the bundled Python environment, artwork, old change notes, UI assets, portions of compatibility code and data, and modifications containing game or third-party text. Their names and hashes remain in the full inventory. The private packaging toolchain is outside this snapshot. You cannot reproduce the complete Steam release from this repository alone.

Steam bundles CPython 3.14.5, Frida 17.24.3 and pefile 2024.8.26. See [upstream links and archive hashes](../workshop/source/dependencies.lock.json), [third-party credits](../workshop/THIRD_PARTY.md) and [optimization credits](../workshop/source/CREDITS172.md). Dependency licenses ship with the Steam package. Stellaris and other mods belong to their respective creators. No additional reuse license for the MyLitleOPT code has been selected for this publication.
