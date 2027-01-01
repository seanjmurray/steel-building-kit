# Is my copy the official one?

Every release has one fingerprint, its SHA-256. Change one byte and it is a different one.

1. Open PowerShell in the folder with the zip and type `Get-FileHash .\*.zip`
   (or `certutil -hashfile NAME_OF_THE_ZIP.zip SHA256`)
2. Compare with the list below, or with the mod's [Nexus page](https://www.nexusmods.com/dirttown/mods/766)
3. Same letters and digits: it is the official file. Different: delete it

| Release | File | SHA-256 |
|---|---|---|
| 1.2.48 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.48.zip` | `6a66b998de0546914f854867d0898b2de5532999c6f452477fca2d849e27acbd` |
| 1.2.48 | `Steel_Kit_for_modders.zip` | `5b2b8864217c6b6977032b66274abee2460be1bb8263c20c66a1b31b8382f4ae` |
| 1.2.44 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.44.zip` | `a46b572dd4bb6a96a6faba94e27847a7a6e02e713a852c0d9e782a67d988a89c` |
| 1.2.44 | `Steel_Kit_for_modders.zip` | `ac41f68e22d6652247ee118528769e853979a090965eabd9e59d42e13cc38a6b` |
| 1.2.37 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.37.zip` | `833807e5d51299c1fcaf47cf858a9911191dab2b11dd372c4880de9b5d8285b9` |
| 1.2.37 | `Steel_Kit_for_modders.zip` | `00c4e0588686b83f6d3594198b21bf9bf9ea9576eb0ae1fde3d9e1271c1b1392` |
| 1.2.26 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.26.zip` | `98e5e4107be1572579b3a917d6c169ab03f096161baf359d07ee402b4601d014` |
| 1.2.26 | `Steel_Kit_for_modders.zip` | `b07a3e4804fb81485fac149b3a455a4bf47c9e321c8e7bc971f13652305dfe5a` |
| 1.2.25 | `Steel_Building_Kit_ADDON_for_CZ_Site_1.2.25.zip` | `5a1280ad3efd8c1b7fc14e5e0adc521e1ff919be067aac995a4ee153259097ad` |
| 1.2.25 | `Steel_Kit_for_modders.zip` | `abbaa46191a1a7dd63a9beb47d2612d93c734e705949435995f6fc91ea61f1fb` |
| 1.2.21 | `Steel_Building_Kit_and_Grid_1.2.21.zip` | `ee1122c4083ac1773128fb4aa9292a4fdb92ee3db5458a35f4e5ff1701f55f10` |
| 1.2.21 | `Steel_Kit_for_modders.zip` | `9906c1b15902de856b8782d65bf35f86331ceeb1f2d31bd6cea1ee0917d68158` |

The kit never asks for a password, never needs administrator rights, and never tells you to switch off your antivirus.
