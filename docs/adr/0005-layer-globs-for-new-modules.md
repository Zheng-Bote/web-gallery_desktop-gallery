---
status: accepted
date: 2026-12-09
supersedes: []
references: [sdd.config.yaml, docs/adr/0002-sdd-config-layers-excludes.md]
---
<!-- DOCTOC SKIP -->

# ADR 0005 — Layer globs for the modules of packages 2 to 4

## Kontext

ADR 0002 declares the three layers of the constitution (`desktop-gallery.sdd`) in `thresholds.layers` as one glob each, listing files by name. A new class belongs to no layer until it is added there.

Packages 2 to 4 of `data/Prioritaetenliste.md` add four modules:

- `GalleryModel` (package 2, `navigation-persistence-and-safe-filter`): read-only gallery model used by `MainWindow`.
- `RestoreBackupDialog` (package 3, `folder-watch-and-metadata-backup`): dialog to restore a metadata backup.
- `MetadataBackup` (package 3, ADR 0003): writes and restores metadata backups.
- `ImageFormats` (package 4, ADR 0004): which formats are read, and how their metadata is written.

Adding a name to an existing glob changes the glob string. Rule SDD-012 compares globs as strings, so it reports the old glob as removed, that is, as a weakening, and requires an ADR. The change itself only widens what the layer threshold sees.

## Entscheidung

1. The Presentation glob adds `GalleryModel` and `RestoreBackupDialog`:
   `{src,include}/{MainWindow,MapWindow,picture_widget,DefaultMetaWidget,GeocodingConfigDialog,ThumbnailDelegate,LoginDialog,GalleryModel,RestoreBackupDialog}.*`
2. The Business Logic glob adds `MetadataBackup.*` and `ImageFormats.*`:
   `{src,include}/{regeocode/**,ImageIndexer.*,rz_photo.*,UploadManager.*,GeoMetadata.*,EncryptedConfig.*,MetadataBackup.*,ImageFormats.*}`
3. The change lands on `main` in its own pull request before packages 2 to 4 are merged, so the feature branches do not each change `sdd.config.yaml`. Until a package is merged its files do not exist; a glob that matches nothing has no effect.
4. Persistence, `exclude`, `profile` and the gate overrides stay unchanged.

## Konsequenzen

Positive:

- Changes to the four modules count toward the layer threshold (`min_layers_touched: 2`) like the existing classes.
- The feature branches need no configuration change and no ADR of their own; no rebase conflicts in `sdd.config.yaml`.

Negative:

- Every further new class again needs a glob change and, because of SDD-012, an ADR. A rule that adds names without counting them as a weakening would remove this cost; it is a matter for sdd, not for this project.

Constitution rules: none change.
