---
status: proposed
date: 2026-12-09
supersedes: []
references: [docs/prd/image-formats-heic.md, docs/design/image-formats-heic.md, docs/adr/0003-metadata-backup-store.md, data/Prioritaetenliste.md]
---
<!-- DOCTOC SKIP -->

# ADR 0004 — HEIC/HEIF: Qt image plugins for pixels, XMP sidecar for metadata writes

## Kontext

Priority list item 3.4 adds HEIC/HEIF (`*.heic`, `*.heif`) to the formats the gallery reads. Two separate problems:

1. **Pixels (thumbnails, viewer, export).** Qt 6 has no portable HEIF reader. Checked on 2026-12-09 with Qt 6.12.1 for macOS: the Qt Image Formats module ships `libqmacheif`, which reads HEIF through Apple's ImageIO; `macdeployqt` (used by `create_dmg.sh`) bundles it. On Linux and Windows Qt ships nothing for HEIF. The priority list names the `qt-heic-image-plugin` (Daniel Novomesky, LGPL-2.1, based on libheif with libde265 for decoding), which supports Qt 6. KDE's `kimageformats` has a comparable `heif` plugin.
2. **Metadata.** Exiv2 reads Exif, IPTC and XMP from HEIF through its BMFF support. It does not write them: checked on 2026-12-09 with Exiv2 0.28.9, `exiv2 -M"set Xmp.dc.title test" file.heic` fails with "Writing to BMFF images is not supported". The address lookup, default metadata, metadata editing in `PictureWidget` and the backup of item 4.2 all write metadata.

## Entscheidung

1. **Pixels:** on macOS the bundled Qt plugin `qmacheif`; on Linux and Windows the `qt-heic-image-plugin` with libheif. It is a runtime dependency that the app can run without: whether HEIF can be decoded is decided at runtime with `QImageReader::supportedImageFormats()`. Without a plugin, HEIC/HEIF files are still indexed and their metadata is shown; thumbnail and viewer show a placeholder with the hint that the HEIF plugin is missing.
2. **Metadata writes for HEIC/HEIF go to an XMP sidecar** next to the image, named `<file name with extension>.xmp` (`IMG_1234.heic.xmp`, darktable/digiKam convention; decided by the human on 2026-12-09). Exif and IPTC values are stored as their XMP equivalents (Exiv2 `copyExifToXmp`/`copyIptcToXmp`). The image file itself is never written.
3. **Metadata reads for HEIC/HEIF** merge the embedded metadata with the sidecar; values from the sidecar win (Exiv2 `copyXmpToExif`/`copyXmpToIptc` for the Exif and IPTC view).
4. **Backup (ADR 0003):** for HEIC/HEIF the backup stores a copy of the sidecar, or the fact that there was none; a restore writes the copy back or deletes a sidecar created by the operation.
5. **Rename:** renaming an image also renames its sidecar.
6. **Exiv2 builds** used for releases must have BMFF support enabled (`EXIV2_ENABLE_BMFF`, on by default since 0.28).
7. WebP is no longer read by the gallery (WebP export stays). This narrows the read formats and needs no further decision.

## Konsequenzen

- No new build-time dependency of the app itself; the plugin is deployed next to the Qt plugins. Packaging for Linux (AppImage) and Windows must add the plugin and libheif/libde265. The repository has no AppImage or Windows packaging scripts yet; until it does, the README documents the plugin as a requirement (e.g. distribution package `qt6-heic-image-plugin` or `kimageformats` with HEIF).
- libde265 decodes HEVC. HEVC is patent-encumbered in some countries; shipping a decoder in binary packages is the packager's decision. On macOS the system decoder is used, so the DMG is not affected.
- Other tools see the metadata only if they read sidecars (digiKam, darktable, Lightroom with its own naming do so to a different degree). Tools that only read the HEIC file see the original metadata.
- The sidecar's modification time must count as a change of the image for the incremental index, otherwise sidecar edits are not picked up.
- Licences: qt-heic-image-plugin and libheif are LGPL; dynamically linked plugins keep the app's MIT licence unaffected. The README lists them.
