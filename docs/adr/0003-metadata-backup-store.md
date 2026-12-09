---
status: proposed
date: 2026-12-09
supersedes: []
references: [docs/prd/folder-watch-and-metadata-backup.md, docs/design/folder-watch-and-metadata-backup.md, data/Prioritaetenliste.md]
---
<!-- DOCTOC SKIP -->

# ADR 0003 — Metadata backup store: Exiv2 `.exv` files in AppDataLocation

## Kontext

Priority list item 4.2 asks for a backup of the existing metadata before the bulk operations address lookup, default metadata and rename, with a way to restore it. The list suggests an XMP sidecar. A backup is a new kind of persisted data next to the SQLite cache and the settings file, so it needs a decision on format and location.

Options for the format:

- **XMP sidecar.** Exiv2 can write one, but an XMP sidecar holds XMP only. Exif and IPTC must be converted to XMP on the way in and back on the way out; that conversion is lossy (maker notes, binary tags, tag types, IPTC repeat order). A restore would not give back the original data.
- **Exiv2 `.exv` container.** Exiv2's own metadata file format holds Exif, IPTC and XMP blocks unchanged. Writing (`ImageFactory::create(ImageType::exv, …)` + `setExifData`/`setIptcData`/`setXmpData`) and reading it needs nothing beyond the Exiv2 library the project already uses.
- **Copy of the whole image file.** Exact, but costs the full image size per file and operation.

Options for the location:

- **Next to the image** (`IMG_1234.jpg.bak.xmp` or similar): clutters the photo folders, collides with sidecars of other tools and with the HEIC/HEIF sidecar `IMG_1234.heic.xmp` planned for item 3.4, and fails in read-only folders.
- **`QStandardPaths::AppDataLocation/backups/`**: one place per user, independent of the photo folders, easy to prune.

## Entscheidung

1. A backup stores the Exif, IPTC and XMP blocks of each file as an Exiv2 `.exv` file. No new dependency.
2. Backups live in `<AppDataLocation>/backups/<yyyyMMdd-HHmmss>-<operation>/`, one folder per bulk operation, with `NNNNNN.exv` files and a `manifest.jsonl` (one JSON object per file, appended as the operation runs, so a crash leaves a readable manifest).
3. The newest 20 operations are kept; older backup folders are deleted when a new operation starts.
4. A file whose backup fails is not changed by the operation.
5. Restoring sets the three blocks from the `.exv` file onto the image (replacing the current blocks) and, for a rename, renames the file back when the old name is free.

## Konsequenzen

- Restores are exact for Exif, IPTC and XMP. The ICC profile and the image data are never touched by the operations and are not backed up.
- Disk use per operation is the metadata size only (typically a few KB to ~100 KB per file).
- Backups of files on removable or network drives stay valid as long as the paths are the same.
- For HEIC/HEIF (item 3.4), whose metadata will be written to an XMP sidecar, the backup copies the sidecar instead; that is decided in the ADR for item 3.4.
- Moving or renaming files outside the app between backup and restore makes the affected entries unrestorable; the restore reports them as skipped.
