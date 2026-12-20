# Check your Steam download · 165.3

[Overview](../README.md) · [Player guide](players.md) · [Full inventory](../checksums/workshop-165.3.sha256) · [Source inventory](../checksums/source-165.3.sha256)

The reference is the Steam subscription to [item 3845476324](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324), downloaded from the Workshop. Steam manifest `973934968159985190` contains 187,954,439 bytes in 464 files. The item was updated on 16 December 2026 UTC.

| Identity | Value |
| --- | --- |
| Version in `descriptor.mod` | `165.3` |
| Build in `mylitleopt.package.json` | `e70ee57b67fe3373913da12f28e0bd6dfd994db873bb31b6bb727f4950f65bbc` |
| SHA-256 of the full inventory file, LF line endings | `e3996d46769131e929c15ee91074b20a1ce107ddf7194b7bfdd73164359d64f9` |

## Check the installer with Windows PowerShell

Open PowerShell **in the downloaded Steam item folder**. These commands read files without starting the installer.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\Install.cmd, .\MyLitleOPT-Setup.exe | Format-List Path,Hash
```

| File | Expected SHA-256 |
| --- | --- |
| `Install.cmd` | `20fcec5a87bd8b254991e99a3f3a9b058ab1677fa3fd0253fc10c43d4fbc8364` |
| `MyLitleOPT-Setup.exe` | `ef58444305bddb0b0996986441556f377b9967bbf8333883e0f68b8ec8906237` |
| `payload/MyLitleOPT.exe` | `c4698ff49c884f8e8c9b3535a0632cf5085ac907c284fa6e139bcab4764fd0ff` |

Hexadecimal letter case does not matter. If a file differs, check the version and the Workshop download first. Avoid running an unexplained mismatch. A matching hash establishes that a file matches this snapshot. It does not certify the behavior of an executable or establish a reproducible build.

## Check the entire download

For the optional check, use a separate trusted Python 3.10+ and a checkout or extracted archive of this repository. Open a terminal at the repository root. Replace the sample path with the folder containing the Workshop `descriptor.mod`. Close the game and let Steam finish downloading first.

```powershell
py -3 -I -B tools/verify.py --workshop "D:\SteamLibrary\steamapps\workshop\content\281990\3845476324"
py -3 -I -B tools/verify.py --source
```

The first command compares the original Steam item directory to all 464 reference hashes. The installed runtime in the game folder has a different layout. The second checks the 245 mirrored files inside this repository. [The checker](../tools/verify.py) uses the Python standard library, reads local files, performs no network operations and refuses links inside the target folder. Exit codes are 0 for a match, 1 for differences and 2 for an incomplete check. Use `py -3 -I -B tools/test_verify.py` to run the synthetic tests in a temporary directory.

## Source coverage

Files under [workshop/](../workshop) retain their Steam relative paths and original bytes. This includes the installer and launcher sources, update runner, priority helper, 51 native C files, JavaScript adapters, selected runtime code and gameplay scripts. The [native index](../workshop/source/native/index.json) maps those 51 files to 50 distinct DLL names. Its hashes belong to the C sources. Compiled DLL hashes are in [edition.json](../workshop/payload/runtime/edition.json). The [runtime manifest](../workshop/release.json) lists 313 payload files.

The mirror omits executable binaries, the bundled Python environment, artwork, old change notes, UI assets, portions of compatibility code and data, and modifications containing game or third-party text. Their names and hashes remain in the full inventory. The original Workshop package contains additional files that may be inspected locally. The private packaging toolchain is outside this snapshot. You cannot rebuild the complete Steam release from this repository alone.

Steam bundles CPython 3.14.5, Frida 17.24.3 and pefile 2024.8.26. See [upstream links and archive hashes](../workshop/source/dependencies.lock.json) and [third-party credits](../workshop/THIRD_PARTY.md). Their license texts ship in the Steam package. Stellaris and other mods belong to their respective creators. No additional reuse license for the MyLitleOPT code has been selected for this publication.
