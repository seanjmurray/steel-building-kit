# Is my copy the official one?

Every release has one fingerprint, its SHA-256. Change one byte and it is a different one.

1. Open PowerShell in the folder with the zip and type `Get-FileHash .\*.zip`
   (or `certutil -hashfile NAME_OF_THE_ZIP.zip SHA256`)
2. Compare with the list below, or with the mod's [Nexus page](https://www.nexusmods.com/dirttown/mods/766)
3. Same letters and digits: it is the official file. Different: delete it

| Release | File | SHA-256 |
|---|---|---|
| 1.2.21 | `Steel_Building_Kit_and_Grid_1.2.21.zip` | `ee1122c4083ac1773128fb4aa9292a4fdb92ee3db5458a35f4e5ff1701f55f10` |
| 1.2.21 | `Steel_Kit_for_modders.zip` | `9906c1b15902de856b8782d65bf35f86331ceeb1f2d31bd6cea1ee0917d68158` |

The kit never asks for a password, never needs administrator rights, and never tells you to switch off your antivirus.
