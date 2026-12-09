/**
 * SPDX-FileComment: The main application window
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file MainWindow.hpp
 * @brief The main application window.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include "GalleryModel.hpp"
#include "ImageIndexer.hpp"
#include "LoginDialog.hpp"
#include "MapWindow.hpp"
#include "MetadataBackup.hpp"
#include "UploadManager.hpp"

#include <QEvent> // Important for changeEvent
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QLabel>
#include <QListView>
#include <QMainWindow>
#include <QPointer>
#include <QProgressBar>
#include <QProgressDialog>
#include <QQueue>
#include <QSettings>
#include <QSet>
#include <QSplitter>
#include <QStandardItemModel>
#include <QTimer>
#include <QTranslator>
#include <QTreeView>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>

#include "rz_metadata.hpp"

/**
 * @class MainWindow
 * @brief The main application window.
 *
 * Coordinates the folder tree, image gallery, metadata operations, and
 * settings. Acts as the central controller for the application.
 */
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  /**
   * @brief Constructor.
   * @param parent The parent widget.
   */
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

  /**
   * @brief Load and apply a specific language.
   * @param lang The language code (e.g., "en", "de").
   */
  void loadLanguage(const QString &lang);

protected:
  /**
   * @brief Event handler for state changes.
   * @param event The event object.
   *
   * NEW: Reacts to language change events.
   */
  void changeEvent(QEvent *event) override;

private slots:
  void openSrcFolder();
  void openSrcFolderRekursive();

  void showAboutDialog(); // NEW

  void onFolderClicked(const QModelIndex &index);
  void onGalleryDoubleClicked(const QModelIndex &index);
  void onIndexerFinished();
  void onDirectoryChanged(const QString &path);
  void onWatchTimeout();
  void onFilesChanged(const QStringList &paths);

  void showContextMenu(const QPoint &pos);
  void showFolderContextMenu(const QPoint &pos);
  void removeSelectedAlbums();
  void exportSelectedToWebP();
  void exportSelectedToAvif();

  void showDefaultMetaWidget();
  void onImageChanged(const QString &path);
  void showRestoreBackupDialog();

  // --- Actions ---
  void selectAllImages();
  void renameSelectedImages();

  void writeDefaultCopyrightToSelection();
  void writeDefaultGpsToSelection();
  void writeAllDefaultsToSelection();

  void setCopyrightAsDefaultFromCurrent();
  void setGpsAsDefaultFromCurrent();
  void setAllAsDefaultFromCurrent();

  void updateDbMetadata(const QString &path);

  void uploadSelectedImages();

  void showMapForSelection();

  // --- GEONAMES / SETTINGS ---
  void openSettingsDialog();
  void startGeoNamesLookup();
  /**
   * @brief Batch reverse geocoding of the queued pictures.
   * @param iniContent Geocoding configuration (decrypted session
   *        configuration or the bundled default configuration).
   */
  void processNextRegeocodeLookup(const QByteArray &iniContent);
  void showGeocodingConfigDialog();

private:
  void setupUi();
  void setupDatabase();
  void createMenu();

  /**
   * @brief Retranslate the UI elements.
   *
   * NEW: Resets texts after a language change.
   */
  void retranslateUi();

  struct RootFolder {
    QString path;
    bool recursive{false};
  };

  struct ScanRequest {
    QString path;
    bool recursive{false};
  };

  QList<RootFolder> loadRootFolders() const;
  void saveRootFolders(const QList<RootFolder> &roots);
  void rememberRootFolder(const QString &path, bool recursive);
  void forgetRootFolders(const QStringList &paths);
  void restoreRootFolders();

  QStringList loadExcludedFolders() const;
  void saveExcludedFolders();
  bool isExcluded(const QString &path) const;
  QString navigationRootFor(const QString &path) const;
  void removeExclusionsUnder(const QString &path);

  void enqueueScan(const QString &path, bool recursive, bool front);
  void startNextScan();
  void clearScanQueue(const QStringList &paths);

  void addFolderToTree(const QString &path, bool recursive, bool select = true);
  void addSubfoldersRecursively(const QString &path, QStandardItem *parentItem);
  void watchFolder(const QString &path);
  void unwatchPaths(const QStringList &paths);
  void showWatchWarning();
  QStringList subtreePaths(QStandardItem *item) const;
  QStandardItem *findFolderItem(const QString &path) const;
  void syncWatchedChildren(const QString &path);

  /**
   * @brief Run a database maintenance job on a worker thread.
   *
   * Cancels an active indexer first and refreshes the gallery model on the
   * GUI thread once the job has finished.
   *
   * @param job Blocking database job; returns true on success.
   * @param doneMessage Status bar text shown on success.
   * @param affectedPaths Queue entries equal to or below these paths are
   *        discarded; an empty list discards the whole queue.
   */
  void runDbMaintenance(std::function<bool()> job, const QString &doneMessage,
                        const QStringList &affectedPaths = {});

  /**
   * @brief Start a metadata backup for a bulk operation on the GUI thread.
   *
   * Shows an error message and returns nothing when the backup directory
   * cannot be created; callers must not start the worker in that case.
   */
  std::optional<MetadataBackup> createBackup(MetadataBackup::Operation op);

  /**
   * @brief The backup root below the platform application data directory.
   */
  QString backupRoot() const;

  /**
   * @brief Restore one stored operation off the GUI thread and refresh the
   * affected folders afterwards.
   */
  void restoreBackup(const QString &backupDir);

  QList<QString> getSelectedFilePaths();

  QSplitter *m_splitter;
  QTreeView *m_treeView;
  QStandardItemModel *m_folderModel;

  QListView *m_galleryView;
  GalleryModel *m_galleryModel;

  QLabel *m_statusLabel;

  RzMetadata::DefaultMetaStruct defaultMeta;

  QTranslator m_translator;
  QTranslator m_translatorQt;
  QString m_currLang;

  // --- NETWORK & SETTINGS ---
  QSettings *m_settings;

  // Pfad zur Regeocode-INI
  QString m_regeocodeConfigPath; ///< Path of the encrypted configuration.
  QByteArray m_regeocodeIni;     ///< Decrypted configuration (session only).
  QString m_regeocodePassword;   ///< Password of the configuration (session only).

  // Queue: Stores paths that still need to be processed
  QQueue<QString> m_geoLookupQueue;

  // Progress indicator for the batch process
  int m_geoTotalCount{0};
  QProgressBar *m_geoProgressBar; // NEW

  // Cancellation of the running address lookup: a set m_geoCancel means a
  // lookup is running; the worker owns a copy of the flag and only accesses
  // this window via a QPointer.
  std::shared_ptr<std::atomic<bool>> m_geoCancel;
  QPointer<QProgressDialog> m_geoProgressDlg;

  // --- GUI MEMBERS (NEW: Must be members for retranslateUi) ---

  // Menus
  QMenu *fileMenu;
  QMenu *langMenu; // NEW
  QMenu *settingsMenu;
  QMenu *metaMenu;
  QMenu *picMenu;
  QMenu *viewMenu;
  QMenu *webpMenu;
  QMenu *avifMenu;
  QMenu *helpMenu; // NEW

  // File Actions
  QAction *openAct;
  QAction *openRecAct;
  QAction *exitAct;
  QAction *actLangEn; // NEW
  QAction *actLangDe; // NEW

  // Settings Actions
  QAction *geoUserAct;
  QAction *geocodingAct;
  QAction *setUploadUrlAct;
  QAction *clearCacheAct;

  // Metadata Actions
  QAction *metaAct;
  QAction *writeCpAct;
  QAction *writeGpsAct;
  QAction *writeAllAct;
  QAction *geoLookupAct;
  QAction *restoreBackupAct;

  // Picture Actions
  QAction *actSelectAll;
  QAction *actRename;
  QAction *actViewMap;

  // View Options
  QAction *actShowCopyright;
  QAction *actShowGps;

  // WebP Options
  QAction *actWebpOversize;
  QAction *actWebpOverwrite;
  QAction *actWebpWatermark;
  QAction *actWebpRename;
  QAction *actExportWebp;

  // AVIF Options
  QAction *actAvifOversize;
  QAction *actAvifOverwrite;
  QAction *actAvifWatermark;
  QAction *actAvifRename;
  QAction *actExportAvif;

  // Help Actions
  QAction *aboutAct; // NEW

  // Uploads
  UploadManager *m_uploader;
  QProgressDialog *m_uploadProgressDlg;
  // folder-watch-and-metadata-backup AC-5: raw pointer, only touched on the
  // GUI thread; the indexer is not auto-deleted and lives until its
  // deleteLater runs.
  ImageIndexer *m_activeIndexer{nullptr};

  // --- Folder watch (AC-1 to AC-6) ---
  QList<ScanRequest> m_scanQueue;
  QFileSystemWatcher *m_folderWatcher{nullptr};
  QTimer *m_watchTimer{nullptr};
  QSet<QString> m_watchedFolders;
  QSet<QString> m_pendingDirs;
  bool m_watchWarningShown{false};
  bool m_watchWarningPending{false};

  // --- Persistent exclusions (AC-12) ---
  QStringList m_excludedFolders;
};