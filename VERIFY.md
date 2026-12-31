# Is my copy the official one?

Every release has one fingerprint, its SHA-256. Change one byte and it is a different one.

1. Open PowerShell in the folder with the zip and type `Get-FileHash .\*.zip`
   (or `certutil -hashfile NAME_OF_THE_ZIP.zip SHA256`)
2. Compare with the list below, or with the mod's [Nexus page](https://www.nexusmods.com/dirttown/mods/766)
3. Same letters and digits: it is the official file. Different: delete it

| Release | File | SHA-256 |
|---|---|---|
| 1.2.25 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.25.zip` | `5a1280ad3efd8c1b7fc14e5e0adc521e1ff919be067aac995a4ee153259097ad` |
| 1.2.25 | `Steel_Kit_for_modders.zip` | `abbaa46191a1a7dd63a9beb47d2612d93c734e705949435995f6fc91ea61f1fb` |
| 1.2.21 | `Steel_Building_Kit_and_Grid_1.2.21.zip` | `ee1122c4083ac1773128fb4aa9292a4fdb92ee3db5458a35f4e5ff1701f55f10` |
| 1.2.21 | `Steel_Kit_for_modders.zip` | `9906c1b15902de856b8782d65bf35f86331ceeb1f2d31bd6cea1ee0917d68158` |

The kit never asks for a password, never needs administrator rights, and never tells you to switch off your antivirus.

## Build it yourself

From 1.2.25 on, the source in `src` gives the two DLLs of the release byte for byte, with MinGW-w64 GCC 13 (win32 threads). The commands are in [BUILD](src/BUILD.md).
