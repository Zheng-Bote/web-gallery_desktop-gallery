# Manual check protocol — image-formats-heic

Manual checks for the acceptance criteria that the automated tests cannot cover
(AC-3, the export lock, and the visual side of AC-4 and AC-5). Run them against
a build of the branch on macOS and on Linux, with and without the HEIF plugin.

## Prerequisites

- A build of this branch and the automated tests (`ctest`). This protocol only
  covers the running application and the installed Qt image plugins.
- At least one HEIC/HEIF file, for example from an iPhone. Keep a copy of the
  file to compare its SHA-256 before and after the metadata checks.
- `exiv2`/`exiftool` to inspect the HEIC file and its sidecar writes.
- macOS: the Qt Image Formats plugin `qmacheif` as shipped with Qt.
- Linux: the distribution package `qt6-heic-image-plugin` (or `kimageformats`
  with the HEIF plugin), or a build of
  `github.com/novomesk/qt-heic-image-plugin` with libheif.

## image-formats-heic AC-3: macOS with `qmacheif`

**Steps**

1. Confirm that the Qt installation ships the plugin, for example
   `find "$QT_DIR" -name 'libqmacheif.dylib'`.
2. Start the application and read the `HEIF plugin support: heic true heif true`
   line in the console (`qInfo()`).
3. Open a folder with a HEIC/HEIF file and wait for the scan.
4. Select the file and open the detail view.

**Expected result**

- image-formats-heic AC-3: the start-up log reports `heic true` and `heif true`.
- image-formats-heic AC-3: the gallery shows the HEIC/HEIF thumbnail, not the
  `HEIF plugin missing` placeholder.
- image-formats-heic AC-3: the detail view shows the image and the EXIF, IPTC
  and XMP tabs keep their values.

## image-formats-heic AC-3: Linux with the HEIF plugin

**Steps**

1. Install `qt6-heic-image-plugin` (or the KDE `kimageformats` HEIF plugin) and
   start the application from a terminal.
2. Read the `HEIF plugin support:` line in the terminal.
3. Open a folder with a HEIC/HEIF file and open the detail view.

**Expected result**

- image-formats-heic AC-3: the start-up log reports `heic true` and `heif true`.
- image-formats-heic AC-3: gallery and detail view show the image, and the
  metadata tabs stay populated.

## image-formats-heic AC-3: Linux without the HEIF plugin

**Steps**

1. Move the HEIF plugin out of the Qt `imageformats` directory (or uninstall
   `qt6-heic-image-plugin`) and start the application from a terminal.
2. Read the `HEIF plugin support:` line in the terminal.
3. Open a folder with a HEIC/HEIF file and wait for the scan.
4. Select the file and open the detail view.
5. Check the EXIF, IPTC and XMP tabs.

**Expected result**

- image-formats-heic AC-3: the start-up log reports `heic false` and
  `heif false`.
- image-formats-heic AC-3: the gallery thumbnail shows the icon and the text
  `HEIF plugin missing` instead of `Loading...`.
- image-formats-heic AC-3: the detail view shows the icon and the text
  `HEIF plugin missing` instead of the picture.
- image-formats-heic AC-3: the EXIF, IPTC and XMP tabs are still populated from
  the HEIC/HEIF file and its sidecar.

## image-formats-heic AC-3 export lock: missing plugin skips the file

**Steps**

1. Without the HEIF plugin (see the previous section), select a HEIC/HEIF file
   in the gallery and choose **Pictures > WebP Export > Export selected to all
   WebP sizes**. Repeat with **AVIF Export**.
2. Open the same file in the detail view and use the WebP and AVIF export menus
   there.
3. With the plugin installed, repeat the step once.

**Expected result**

- image-formats-heic AC-3 export lock: both bulk exports report the file under
  the text `HEIF plugin missing` and skip it; no decode error or crash appears.
- image-formats-heic AC-3 export lock: the single-image exports in the detail
  view show `HEIF plugin missing` and start no export.
- image-formats-heic AC-3 export lock: with the plugin installed the export runs
  as before and writes the `WebP/` and `AVIF/` folders.

## image-formats-heic AC-4: editing a HEIC writes the sidecar only

**Steps**

1. Note the SHA-256 of the HEIC/HEIF file, for example
   `shasum -a 256 IMG_1234.heic`.
2. Open the file in the detail view, double-click an EXIF, IPTC or XMP value,
   change it and click **save**.
3. Check the folder for `IMG_1234.heic.xmp` and read the value from the sidecar.
4. Compare the SHA-256 of the HEIC/HEIF file with the value from step 1.
5. Refresh the gallery and check the Copyright and GPS overlays.

**Expected result**

- image-formats-heic AC-4: the change appears in
  `<file name with extension>.xmp` next to the image.
- image-formats-heic AC-4: the HEIC/HEIF file has the same SHA-256 as before
  the edit.
- image-formats-heic AC-4: the gallery shows the changed value after the
  refresh.

## image-formats-heic AC-5: sidecar values override embedded values

**Steps**

1. Read the embedded Copyright of the HEIC/HEIF file with `exiv2`.
2. Write a different Copyright into the sidecar, for example with
   `exiv2 -M"set Xmp.dc.rights Sidecar Owner" IMG_1234.heic.xmp`, and add or
   change a GPS position in the sidecar as well. The sidecar must already
   exist: create it first with an edit in the detail view (see AC-4) or with
   `exiv2`, because a missing `IMG_1234.heic.xmp` cannot be edited in place.
3. Rescan the folder or restart the application.
4. Check the gallery Copyright column, the detail view and the map tab.

**Expected result**

- image-formats-heic AC-5: the gallery Copyright column shows the sidecar value,
  not the embedded one.
- image-formats-heic AC-5: the detail view shows the sidecar value and the map
  uses the GPS position from the sidecar.
- image-formats-heic AC-5: removing the sidecar makes the embedded values
  visible again; an embedded value can be overridden but not deleted through
  the sidecar.
