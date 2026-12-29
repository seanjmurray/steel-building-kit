# Is my copy the official one?

Every release has one fingerprint, its SHA-256. Change one byte and it is a different one.

1. Open PowerShell in the folder with the zip and type `Get-FileHash .\*.zip`
   (or `certutil -hashfile NAME_OF_THE_ZIP.zip SHA256`)
2. Compare with the list below, or with the mod's [Nexus page](https://www.nexusmods.com/dirttown/mods/766)
3. Same letters and digits: it is the official file. Different: delete it

| Release | File | SHA-256 |
|---|---|---|
| 1.2.0 | `Steel_Building_Kit_and_Grid_1.2.0.zip` | `bcc791d8442bc6e7e13082f7cf4d00cba048bc8982bd274df893c316725d7a91` |

The kit never asks for a password, never needs administrator rights, and never tells you to switch off your antivirus.
