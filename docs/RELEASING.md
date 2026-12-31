# From GitHub to Nexus Mods

A full release on GitHub goes to [Nexus](https://www.nexusmods.com/dirttown/mods/766) by itself. Drafts and pre-releases stay on GitHub.

## Set up once

1. On Nexus, open the Files tab of the mod page and then **Advanced**. Note the file ID of the main file and the mod ID
2. On GitHub, open Settings > Environments and make one called `nexus`
   - Under **Required reviewers** add yourself. Every upload then waits for your click
   - Add the secret `NEXUSMODS_API_KEY` with your key from https://www.nexusmods.com/settings/api-keys. Never put the key in a file, an issue or a chat
3. Under Settings > Secrets and variables > Actions > **Variables**, add `NEXUS_FILE_ID` and `NEXUS_MOD_ID`

Until step 3 is done, a release is only checked.

## Each release

Every build that leaves the workshop has its own number, test builds too. So a release may skip numbers.

1. The tag has dots: `v1.2.26`. Push the source with the new version in `src/api.h` and both `.rc` files, its section at the top of `CHANGELOG.md`, and `checksums/VERSION.sha256`
2. On GitHub, make a release with the tag `vVERSION` and attach `Steel_Building_Kit_ADDON_for_CZ_Site_VERSION.zip` and `Steel_Kit_for_modders.zip` before you publish it. Only the first one goes to Nexus
3. Approve the upload under Actions

It stops before Nexus if the checksum differs, a version does not match, or the zip holds a file that is not the kit's.

On Nexus it adds the new file, moves the old one to the archived files, and updates the mod's version and changelog. The description, pictures and posts stay as they are.

## By hand

Actions > Nexus > Run workflow, with the tag. Without the tick it only checks. If an upload fails, look at the Nexus page before you run it again: a second run adds the file and the changelog a second time.
