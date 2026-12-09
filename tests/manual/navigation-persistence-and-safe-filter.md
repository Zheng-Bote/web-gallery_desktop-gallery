# Manual check protocol — navigation-persistence-and-safe-filter

Manual checks for the acceptance criteria that the automated tests cannot cover
(AC-1 … AC-4). Run them against a build of the branch before merging.

## Prerequisites

- Two folders with indexed images; one of them with at least one subfolder.
- A removable drive or a folder that can be renamed or unmounted temporarily
  for the missing-root check.
- The automated tests (`ctest`) pass; this protocol only covers restart and UI
  behaviour.

## navigation-persistence-and-safe-filter AC-1: restore roots after restart

**Steps**

1. Open the first folder with **File > Open Folder...**.
2. Open the second folder with **File > Open Folder (Recursive)...**.
3. Note the order of the two roots and the subfolders of the recursive root.
4. Quit the application and start it again.
5. Click both restored roots in the navigation.

**Expected result**

- navigation-persistence-and-safe-filter AC-1: both roots are back in the
  navigation in the same order, and the recursive root shows its subfolders.
- navigation-persistence-and-safe-filter AC-1: the normal root has no
  subfolders, so its mode is unchanged.
- navigation-persistence-and-safe-filter AC-1: clicking a root shows its images
  from the SQLite cache immediately; no new scan runs and the status bar does
  not show `Scanning...`.

## navigation-persistence-and-safe-filter AC-2: no duplicate entry

**Steps**

1. Open a folder with **File > Open Folder...** and keep the application
   running.
2. Open the same folder again with **File > Open Folder (Recursive)...**.
3. Restart the application.

**Expected result**

- navigation-persistence-and-safe-filter AC-2: the navigation still contains
  exactly one root for that folder, and the saved list has exactly one entry.
- navigation-persistence-and-safe-filter AC-2: the root keeps its original
  position and now shows the subfolders, because the mode was updated to the
  last choice.

## navigation-persistence-and-safe-filter AC-3: missing root stays saved

**Steps**

1. Open a folder from a removable drive with **File > Open Folder...**.
2. Quit the application, unmount the drive (or rename the folder), and start
   the application again.
3. Remount the drive (or restore the folder name) and start the application
   once more.

**Expected result**

- navigation-persistence-and-safe-filter AC-3: while the folder does not exist,
  it is not shown in the navigation.
- navigation-persistence-and-safe-filter AC-3: the entry is still stored under
  `Navigation/roots` in `desktop-gallery.ini` while it is hidden.
- navigation-persistence-and-safe-filter AC-3: after the folder exists again,
  the root appears again after the restart.

## navigation-persistence-and-safe-filter AC-4: remove album and clear cache

**Steps**

1. Open two root folders, then right-click one root and choose
   **Remove Album...**, and confirm.
2. Restart the application.
3. Open two root folders again, choose **Settings > Clear Database Cache...**,
   and confirm.
4. Restart the application.

**Expected result**

- navigation-persistence-and-safe-filter AC-4: after step 2 only the remaining
  root is in the navigation; the removed root is gone from the saved list too.
- navigation-persistence-and-safe-filter AC-4: after step 4 the navigation is
  empty and the saved list under `Navigation/roots` is empty; the gallery shows
  no images.
