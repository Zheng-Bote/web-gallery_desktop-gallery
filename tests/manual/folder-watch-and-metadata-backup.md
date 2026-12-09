# Manual check protocol — folder-watch-and-metadata-backup

Manual checks for the acceptance criteria that the automated tests cannot cover
(AC-1, AC-2, AC-4, AC-5, AC-6, the restore dialog of AC-9, AC-11 and the
restart part of AC-12). Run them against a build of the branch before merging.

## Prerequisites

- Two folders with indexed images; one of them has at least one subfolder.
- A second program that can copy images into a folder and change metadata, for
  example `cp` and `exiftool`.
- The automated tests (`ctest`) pass; this protocol only covers the running
  application, the file system watcher and restart behaviour.

## folder-watch-and-metadata-backup AC-1: new image appears by itself

**Steps**

1. Open a folder with **File > Open Folder...** and keep the application open.
2. Copy a new JPEG into that folder with another program.
3. Watch the gallery without clicking in the application.

**Expected result**

- folder-watch-and-metadata-backup AC-1: the new image appears in the gallery
  within 5 s, without opening the folder again.
- folder-watch-and-metadata-backup AC-1: the status bar reports a completed
  scan; no error dialog appears.

## folder-watch-and-metadata-backup AC-2: metadata change refreshes values and preview

**Steps**

1. Open a folder with an indexed image and select it.
2. Change the Copyright and the GPS coordinates of that image with another
   program, for example
   `exiftool -Copyright="New Owner" -GPSLatitude=52.5200 -GPSLatitudeRef=N -GPSLongitude=13.4050 -GPSLongitudeRef=E photo.jpg`.
   Run exiftool without `-overwrite_original_in_place`: it writes a temporary
   file and renames it over the original, which is the case AC-2 describes.
3. Wait without clicking in the application.

**Expected result**

- folder-watch-and-metadata-backup AC-2: the gallery shows the new Copyright
  and GPS values within 5 s.
- folder-watch-and-metadata-backup AC-2: the preview is generated again, so a
  changed image content is visible as well.

## folder-watch-and-metadata-backup AC-4: restored roots are scanned in the background

**Steps**

1. Open two folders, one normal and one recursive, then quit the application.
2. Add at least one new image to each folder while the application is closed.
3. Start the application again and immediately click in the navigation and
   scroll the gallery.

**Expected result**

- folder-watch-and-metadata-backup AC-4: both restored roots are scanned in the
  background in the mode they were saved with; the new images appear without
  opening a folder again.
- folder-watch-and-metadata-backup AC-4: the window stays responsive during the
  scans; the UI does not freeze.

## folder-watch-and-metadata-backup AC-5: bursts are coalesced, one scan at a time

**Steps**

1. Open a folder with **File > Open Folder...** and wait for the scan to finish.
2. Copy about 500 images into that folder in one go.
3. While the burst is still being processed, open another folder with
   **File > Open Folder...**.

**Expected result**

- folder-watch-and-metadata-backup AC-5: the burst triggers only a few scans,
  not one scan per file.
- folder-watch-and-metadata-backup AC-5: at most one scan runs at a time; the
  status bar shows the scans one after another.
- folder-watch-and-metadata-backup AC-5: the scan started by the watcher does
  not abort the scan started by **Open Folder...**; both folders end up
  complete.

## folder-watch-and-metadata-backup AC-6: remove album and cache clear stop watching

**Steps**

1. Open a recursive root with a subfolder and note both entries in the
   navigation.
2. Right-click the subfolder and choose **Remove Album...**, then confirm.
3. Copy a new image into the removed subfolder on disk.
4. Choose **Settings > Clear Database Cache...**, then confirm.
5. Copy a new image into a previously watched folder.

**Expected result**

- folder-watch-and-metadata-backup AC-6: after **Remove Album...** the removed
  subtree is gone from the navigation and no scan re-adds it when files change
  in it.
- folder-watch-and-metadata-backup AC-6: **Clear Database Cache...** stops
  watching every folder, so later file changes do not start a scan; the
  navigation and the gallery stay empty.

## folder-watch-and-metadata-backup AC-9: restore dialog lists and restores a backup

**Steps**

1. Select several images and choose **Metadata > Write default Copyright to
   selected**; wait for the operation to finish.
2. Rename one of those images under **Pictures > Rename selected to Timestamp**
   and wait for the operation to finish.
3. Change the Copyright of one of the remaining images with another program
   and note the old names of the renamed image.
4. Choose **Metadata > Restore Backup...**.
5. Check the table, select the **rename** operation and click **Restore**, then
   confirm.
6. Select the **default copyright** operation and click **Restore**, then
   confirm. The rename backup is restored first, so the copyright entries
   refer to the restored file names.
7. Skipped case: repeat steps 1 and 2 with a single image, create a new file
   with the old name of the renamed image, then restore the rename operation.

**Expected result**

- folder-watch-and-metadata-backup AC-9: the dialog lists the stored operations
  newest first with time, a readable operation name and the number of files.
- folder-watch-and-metadata-backup AC-9: after restoring the rename backup, the
  renamed image has its old name back when that name is free; the copyright
  backup then restores the metadata of the images to the state before step 1.
- folder-watch-and-metadata-backup AC-9: the gallery shows the restored values
  and names, and skipped files (for example a file deleted in between) are
  reported by name.
- folder-watch-and-metadata-backup AC-9: in the skipped case the file whose old
  name is taken is not overwritten; it is reported as skipped and keeps its new
  name.
- folder-watch-and-metadata-backup AC-9: the restored operation stays in the
  list; restoring it a second time is harmless.

## folder-watch-and-metadata-backup AC-11: backup and restore keep the UI responsive

**Steps**

1. Select about 300 images and start **Metadata > Address lookup for selected
   pictures** (or **Write ALL default Metadata to selected**).
2. While the operation runs, move the window, scroll the gallery and click in
   the navigation.
3. Choose **Metadata > Restore Backup...** and restore the operation that just
   ran; again interact with the window while the restore is running.

**Expected result**

- folder-watch-and-metadata-backup AC-11: the window stays responsive during
  backup and restore; scrolling, selection and navigation keep working.
- folder-watch-and-metadata-backup AC-11: the status bar reports progress and
  the completion message names the restored and skipped files.

## folder-watch-and-metadata-backup AC-12: removed subfolder stays removed

**Steps**

1. Open a recursive root that contains a subfolder with images.
2. Right-click the subfolder and choose **Remove Album...**, then confirm.
3. Copy new images into the removed subfolder on disk and wait.
4. Restart the application.
5. Open the recursive root's parent folder again with
   **File > Open Folder...** (or the removed subfolder itself).

**Expected result**

- folder-watch-and-metadata-backup AC-12: the removed subfolder does not come
  back after the watcher events, a scan or a restart, and its images are not
  listed.
- folder-watch-and-metadata-backup AC-12: opening the folder or one of its
  parents again removes the exclusions at or below it, so the subfolder and its
  images appear again.
