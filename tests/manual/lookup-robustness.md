# Manual check protocol — lookup-robustness

Manual checks for the acceptance criteria that the automated tests cannot cover
(AC-4, AC-5, AC-6). Run them against a build of the branch before merging.

## Prerequisites

- A folder with at least ten images that carry GPS coordinates.
- A working geocoding configuration (`Settings > Geocoding...`) or the bundled
  **Default API (Nominatim)**; a per-API `slowdown` of a few seconds makes the
  cancel steps easy to hit.
- The automated tests (`ctest`) pass; this protocol only covers the UI and
  shutdown behaviour.

## lookup-robustness AC-4: progress dialog and cancellation

**Steps**

1. Select the GPS images in the gallery and start the address lookup.
2. Watch the progress dialog while the batch runs.
3. Press **Cancel** once a few images have been processed.

**Expected result**

- A modal progress dialog shows the processed / total count with a **Cancel**
  button.
- After **Cancel**, no further file is edited; the status bar reads
  `Lookup cancelled (<n> of <m> images processed).`
- The gallery is refreshed (`select()`), metadata already written to earlier
  images stays in place, and no error dialog appears.

## lookup-robustness AC-5: cancel the lookup when the app is closed

**Steps**

1. Start an address lookup over many images with a long `slowdown`.
2. Close the main window while the lookup is still running.

**Expected result**

- The application quits within the 3 s worker grace period instead of hanging.
- No crash, no access to the destroyed window (no use-after-free warning or
  dialog), and no further metadata is written after shutdown.

## lookup-robustness AC-6: a second lookup does not start

**Steps**

1. Start an address lookup and leave it running.
2. Trigger the address lookup again (menu action or shortcut).

**Expected result**

- No second lookup, progress dialog or worker starts.
- The status bar reports `A lookup is already running.`
- The first lookup continues unaffected.
