---
feature: lookup-robustness
status: draft
archive-after:
touches:
  - src/MainWindow.cpp
  - include/MainWindow.hpp
  - src/regeocode/re_geocode_core.cpp
  - include/regeocode/re_geocode_core.hpp
  - src/regeocode/http_client.cpp
  - include/regeocode/http_client.hpp
  - src/regeocode/quota_manager.cpp
  - include/regeocode/quota_manager.hpp
  - src/UploadManager.cpp
  - include/UploadManager.hpp
  - CMakeLists.txt
  - tests/**
  - i18n/gallery_de.ts
  - i18n/gallery_en.ts
  - README.md
  - CHANGELOG.md
  - data/Prioritaetenliste.md
---

# Tech Spec — Lookup robustness: quota file location and cancellable lookup/upload (`lookup-robustness`)

Setzt das PRD `docs/prd/lookup-robustness.md` um. Die Verfassung hat Vorrang; diese Tech Spec darf sie präzisieren, nie lockern.

## Architektur

`regeocode` bleibt frei von Qt (Business-Logik, C++-Standardbibliothek, curl). Qt-spezifisches (Pfade, Dialoge, Threads) bleibt in `MainWindow`.

**Quota-Pfad (AC-1, AC-2).** Eine freie Funktion in `regeocode` löst den konfigurierten Pfad gegen ein übergebenes Basisverzeichnis auf. `MainWindow::processNextRegeocodeLookup` übergibt `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)` und legt das Verzeichnis mit `QDir().mkpath()` an, bevor der `ReverseGeocoder` entsteht. `QuotaManager::save()` meldet einen Schreibfehler auf `std::cerr`, statt ihn zu verschlucken.

**Abbruch im Geocoder (AC-3).** Ein gemeinsames Abbruch-Flag `std::shared_ptr<std::atomic<bool>>` wird an `ReverseGeocoder` und `HttpClient` übergeben.
- `ReverseGeocoder::throttle()` wartet in Schritten von höchstens 100 ms bis zum Zeitpunkt `slot` und prüft dabei das Flag. Ist es gesetzt, wirft es `regeocode::CancelledError`.
- `HttpClient::get()` setzt `CURLOPT_NOPROGRESS = 0` und eine `CURLOPT_XFERINFOFUNCTION`, die bei gesetztem Flag `1` zurückgibt. curl bricht dann mit `CURLE_ABORTED_BY_CALLBACK` ab; `get()` wirft `CancelledError`. curl ruft die Funktion auch während des Verbindungsaufbaus etwa jede Sekunde auf, häufiger bei Datenverkehr; daher die Grenze von 2 s für HTTP in AC-3.
- Ohne gesetztes Flag (nullptr oder `false`) bleibt das Verhalten unverändert.

**Lookup in `MainWindow` (AC-4 bis AC-6).**
- Neue Member: `std::shared_ptr<std::atomic<bool>> m_geoCancel` und `QPointer<QProgressDialog> m_geoProgressDlg`. Ein laufender Lookup ist daran erkennbar, dass `m_geoCancel` gesetzt ist; nach Ende oder Abbruch wird es zurückgesetzt.
- `startGeoNamesLookup()` prüft zuerst, ob ein Lookup läuft (AC-6), und meldet das in der Statuszeile.
- `processNextRegeocodeLookup()` erzeugt ein neues Flag und einen `QProgressDialog` (Maximum = Zahl der Dateien, `Qt::WindowModal`); dessen Signal `canceled` setzt das Flag.
- Der Worker fängt `QPointer<MainWindow> safeThis` (wie bei den Bulk-Metadaten-Jobs) und das Flag als Kopie des `shared_ptr`, nicht `this`. Er prüft das Flag vor jeder Datei. `CancelledError` wird vor `std::exception` gefangen und beendet die Schleife; die Timezone-Abfrage darf den Abbruch nicht verschlucken.
- UI-Aktualisierungen laufen per `QMetaObject::invokeMethod(QCoreApplication::instance(), [safeThis, …] { if (!safeThis) return; … }, Qt::QueuedConnection)`: `safeThis` wird nur im GUI-Thread dereferenziert.
- Fortschrittsdialoge werden programmatisch mit `reset()` geschlossen, nie mit `close()`: `QProgressDialog::closeEvent()` sendet `canceled()` und würde einen Abbruch auslösen.
- Abschluss: bei Abbruch Statuszeile „Lookup cancelled (%1 of %2 images processed).“, kein Abschlussdialog; sonst wie bisher. In beiden Fällen Dialog schließen, `m_galleryModel->select()`, `m_geoCancel` zurücksetzen.
- `~MainWindow()` setzt ein vorhandenes Flag, bevor es wie bisher `waitForDone(3000)` aufruft (AC-5). Weil der Worker das Flag selbst besitzt und `QPointer` nur im GUI-Thread auswertet (Empfänger der `invokeMethod`-Aufrufe ist `QCoreApplication::instance()`, nicht das Fenster), ist ein Worker, der länger als 3 s läuft, unschädlich.

**Upload (AC-7).**
- `UploadManager::cancel()`: leert `m_queue`, setzt `m_cancelled = true`, bricht die laufende Anfrage über `QPointer<QNetworkReply> m_currentReply` mit `abort()` ab, setzt `m_state = IDLE`, `m_isRefreshing = false` und sendet das neue Signal `cancelled()`.
- `login()`, `startNextUpload()` und `performTokenRefresh()` merken sich ihre Anfrage in `m_currentReply`; `login()` und `uploadFiles()` setzen `m_cancelled = false`.
- `onNetworkFinished()` gibt bei `m_cancelled` oder `QNetworkReply::OperationCanceledError` nur `reply->deleteLater()` aus und kehrt zurück: kein Refresh, kein Retry, kein `loginFailed`, kein `fileUploaded`.
- `MainWindow::uploadSelectedImages()` verbindet `QProgressDialog::canceled` mit `UploadManager::cancel()` und `UploadManager::cancelled` mit Schließen des Dialogs und der Statuszeile „Upload cancelled.“. Der Block `if (m_uploadProgressDlg->wasCanceled()) { // Todo: Cancel logic }` entfällt.

## Schnittstellen

```cpp
namespace regeocode {
/// Thrown when a lookup was cancelled through the cancel flag.
class CancelledError : public std::runtime_error { using runtime_error::runtime_error; };

using CancelFlag = std::shared_ptr<const std::atomic<bool>>;

/// Resolve the configured quota file against base_dir.
/// Empty -> base_dir / "quota_status.json"; relative -> base_dir / configured;
/// absolute -> unchanged.
std::filesystem::path resolve_quota_path(const std::string &configured,
                                         const std::filesystem::path &base_dir);

class HttpClient {
  void set_cancel_flag(CancelFlag flag);           // new
  virtual HttpResponse get(const std::string &url, long timeout = 10) const;
};

class ReverseGeocoder {
  void set_cancel_flag(CancelFlag flag);           // new, forwards to HttpClient
};
}

class UploadManager : public QObject {
public:
  void cancel();                                   // new
signals:
  void cancelled();                                // new
};
```

`Configuration::quota_file_path` erhält als Vorgabe den leeren String; die Auflösung übernimmt `resolve_quota_path`. Die Konstruktoren von `ReverseGeocoder` und `QuotaManager` nehmen den Pfad als `std::filesystem::path` (Windows: keine Umkodierung über die ANSI-Codepage); ein `std::string` wird weiter implizit umgewandelt, die Vorgabe `"quota_status.json"` bleibt.

## Datenmodell

Keine Änderung am SQLite-Schema. Neuer Speicherort der Quota-Datei: `<AppDataLocation>/quota_status.json` (bzw. der relative Name aus `quota-file`). Format unverändert; keine Migration (Entscheidung vom 2026-12-09): Die Tageszähler starten einmalig neu.

## Tests

Neues Test-Target mit Qt Test (`Qt6::Test`, Modul der bestehenden Abhängigkeit Qt 6), registriert über `enable_testing()`/`add_test()` und nur gebaut, wenn `BUILD_TESTING` an ist. Es bildet den Kern, den Paket 3 (`tests-and-ci`) erweitert. Die Tests binden die benötigten Quellen (`regeocode`, `UploadManager`) direkt ein; `MainWindow` wird nicht in Tests gebaut.

## Umsetzung der Akzeptanzkriterien

| AC | Umsetzung | Test |
|---|---|---|
| AC-1 | `regeocode::resolve_quota_path`, `MainWindow::processNextRegeocodeLookup` | `tests/test_regeocode_cancel.cpp`: `resolveQuotaPath_ac1_*` |
| AC-2 | `regeocode::resolve_quota_path` | `tests/test_regeocode_cancel.cpp`: `resolveQuotaPath_ac2_absolute` |
| AC-3 | `ReverseGeocoder::throttle`, `HttpClient::get` | `tests/test_regeocode_cancel.cpp`: `throttle_ac3_cancel`, `httpGet_ac3_cancel` (lokaler `QTcpServer`, der nie antwortet) |
| AC-4 | `MainWindow::processNextRegeocodeLookup` | manuell, `tests/manual/lookup-robustness.md` |
| AC-5 | `MainWindow::~MainWindow`, Worker mit `QPointer` | manuell, `tests/manual/lookup-robustness.md` |
| AC-6 | `MainWindow::startGeoNamesLookup` | manuell, `tests/manual/lookup-robustness.md` |
| AC-7 | `UploadManager::cancel`, `onNetworkFinished`, `MainWindow::uploadSelectedImages` | `tests/test_upload_cancel.cpp`: `cancelDuringLogin_ac7`, `cancelDuringUpload_ac7` (lokaler `QTcpServer`) |

## Sicherheit

- Keine neuen Netzwerkziele, keine Schlüssel. Die Quota-Datei enthält nur Zähler je API und Datum.
- Der Wechsel von rohem `this` zu `QPointer` im Lookup-Worker beseitigt einen möglichen Use-after-free beim Beenden.
- GUI-Thread bleibt frei: Der Abbruch setzt nur ein atomares Flag bzw. ruft `QNetworkReply::abort()` im GUI-Thread auf.

## Offene Punkte

- Keine. `Qt6::Test` gilt als Teil der bestehenden Abhängigkeit Qt 6 und braucht kein ADR (Entscheidung vom 2026-12-09).
