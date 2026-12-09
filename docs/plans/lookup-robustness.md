---
feature: lookup-robustness
status: draft
archive-after:
---

# Plan — Lookup robustness: quota file location and cancellable lookup/upload (`lookup-robustness`)

Reihenfolge der Umsetzung. Jede Task nennt das Akzeptanzkriterium, auf das sie einzahlt.

## Tasks

- [ ] AC-1 AC-2 `regeocode::resolve_quota_path`; `Configuration::quota_file_path` mit leerer Vorgabe; Fehlermeldung in `QuotaManager::save()`
- [ ] AC-1 `MainWindow::processNextRegeocodeLookup`: AppDataLocation auflösen, Verzeichnis anlegen
- [ ] AC-3 `CancelledError`, `CancelFlag`; unterbrechbares `ReverseGeocoder::throttle`; curl-Abbruch über `CURLOPT_XFERINFOFUNCTION` in `HttpClient::get`
- [ ] AC-4 AC-6 Fortschrittsdialog, Abbruch-Flag und Sperre gegen Doppelstart in `MainWindow`; Worker mit `QPointer` und `CancelledError`-Behandlung
- [ ] AC-5 `~MainWindow` setzt das Abbruch-Flag vor `waitForDone`
- [ ] AC-7 `UploadManager::cancel()`, Signal `cancelled()`, Behandlung von `OperationCanceledError`; Anbindung in `MainWindow::uploadSelectedImages`
- [ ] AC-1 AC-2 AC-3 AC-7 Qt-Test-Target (`BUILD_TESTING`) mit `tests/test_regeocode_cancel.cpp` und `tests/test_upload_cancel.cpp`
- [ ] AC-4 AC-5 AC-6 Manuelles Prüfprotokoll `tests/manual/lookup-robustness.md`
- [ ] AC-1 AC-4 AC-7 Übersetzungen (`tr()`, `.ts`-Dateien), CHANGELOG, README (Speicherort der Quota-Datei, Abbruch); Punkte 1.1 und 1.2 in `data/Prioritaetenliste.md` abhaken
