
#include <inicpp.h>
/**
 * SPDX-FileComment: Main Application Logic
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file MainWindow.cpp
 * @brief Main Application Logic.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "DatabaseManager.hpp"
#include "DefaultMetaWidget.hpp"
#include "EncryptedConfig.hpp"
#include "GeoMetadata.hpp"
#include "GeocodingConfigDialog.hpp"
#include "ImageFormats.hpp"
#include "ImageIndexer.hpp"
#include "LoginDialog.hpp"
#include "MainWindow.hpp"
#include "MapWindow.hpp"
#include "MetadataBackup.hpp"
#include "RestoreBackupDialog.hpp"
#include "ThumbnailDelegate.hpp"
#include "picture_widget.h"
#include "regeocode/adapter_registry.hpp"
#include "regeocode/re_geocode_core.hpp"
#include "rz_config.hpp"
#include "rz_photo.hpp"

#include <filesystem>

#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QGuiApplication>
#include <QHash>
#include <QHeaderView>
#include <QImageReader>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmapCache>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStatusBar>
#include <QThreadPool>
#include <QtConcurrent>

// Network & JSON
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

// --- Helper for the single path normal form ---
// navigation-persistence-and-safe-filter AC-1 to AC-4: saved paths, tree
// entries and comparisons all use the same normal form.
static QString normalizedPath(const QString &path) {
  return QDir::cleanPath(QDir(path).absolutePath());
}

// folder-watch-and-metadata-backup AC-12: path comparisons use an appended
// '/', so "/a/b" does not match "/a/bc".
static bool isPathAtOrBelow(const QString &path, const QString &folder) {
  if (path == folder)
    return true;
  const QString prefix = folder.endsWith('/') ? folder : folder + '/';
  return path.startsWith(prefix);
}

// Item role of a navigation root that stores whether it was opened
// recursively.
static constexpr int kRecursiveRole = Qt::UserRole + 1;

// --- Helper for syncing the default structure ---
static void synchronizeMetaStruct(RzMetadata::DefaultMetaStruct &meta) {
  // EXIF -> XMP & IPTC
  QHashIterator<QString, QString> iE(meta.exifDefault);
  while (iE.hasNext()) {
    iE.next();
    if (!iE.value().isEmpty()) {
      if (RzMetadata::exif_to_xmp.contains(iE.key()))
        meta.xmpDefault[RzMetadata::exif_to_xmp[iE.key()]] = iE.value();
      if (RzMetadata::exif_to_iptc.contains(iE.key()))
        meta.iptcDefault[RzMetadata::exif_to_iptc[iE.key()]] = iE.value();
    }
  }
  // IPTC -> EXIF & XMP
  QHashIterator<QString, QString> iI(meta.iptcDefault);
  while (iI.hasNext()) {
    iI.next();
    if (!iI.value().isEmpty()) {
      if (RzMetadata::iptc_to_exif.contains(iI.key()))
        meta.exifDefault[RzMetadata::iptc_to_exif[iI.key()]] = iI.value();
      if (RzMetadata::iptc_to_xmp.contains(iI.key()))
        meta.xmpDefault[RzMetadata::iptc_to_xmp[iI.key()]] = iI.value();
    }
  }
  // XMP -> EXIF & IPTC
  QHashIterator<QString, QString> iX(meta.xmpDefault);
  while (iX.hasNext()) {
    iX.next();
    if (!iX.value().isEmpty()) {
      if (RzMetadata::xmp_to_exif.contains(iX.key()))
        meta.exifDefault[RzMetadata::xmp_to_exif[iX.key()]] = iX.value();
      if (RzMetadata::xmp_to_iptc.contains(iX.key()))
        meta.iptcDefault[RzMetadata::xmp_to_iptc[iX.key()]] = iX.value();
    }
  }
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  // image-formats-heic AC-3: log once at start-up whether a HEIF decoder is
  // available. Without it the gallery still indexes HEIC/HEIF and shows the
  // metadata, but thumbnails and the viewer use the placeholder.
  const QList<QByteArray> imageFormats = QImageReader::supportedImageFormats();
  qInfo() << "HEIF plugin support:"
          << "heic" << imageFormats.contains(QByteArrayLiteral("heic"))
          << "heif" << imageFormats.contains(QByteArrayLiteral("heif"));

  m_statusLabel = new QLabel(this);
  statusBar()->addWidget(m_statusLabel);

  m_uploadProgressDlg = nullptr;
  m_uploader = new UploadManager(this);

  // Settings Pfad (ConfigLocation ist sicherer als AppDir)
  QString configDir =
      QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
  QDir dir(configDir);
  if (!dir.exists())
    dir.mkpath(".");

  QString iniPath = dir.filePath("desktop-gallery.ini");
  m_settings = new QSettings(iniPath, QSettings::IniFormat, this);
  qDebug() << "[Init] Settings Path:" << iniPath;

  // Regeocode-INI Pfad aus Settings laden
  m_regeocodeConfigPath =
      m_settings->value("Regeocode/configPath", "").toString();

  // Network

  setupDatabase();
  setupUi();
  createMenu();
  m_excludedFolders = loadExcludedFolders();
  restoreRootFolders();

  // --- LOAD LANGUAGE ---
  QString sysLang = QLocale::system().name().left(2).toLower();
  if (sysLang != "de")
    sysLang = "en";

  // Important: Default value must be sysLang if key does not exist
  QString savedLang = m_settings->value("Language/current", sysLang).toString();

  //qDebug() << "[Init] Language Detection: System=" << sysLang
  //         << " | Saved in INI=" << savedLang;

  // Here the language is applied
  loadLanguage(savedLang);

  // folder-watch-and-metadata-backup AC-6: the watcher limit warning is shown
  // after the language is loaded and the restored scans' status. While a scan
  // is running or queued, onIndexerFinished() reports it instead, so the
  // "Scan complete." text cannot overwrite it.
  if (!m_activeIndexer && m_scanQueue.isEmpty())
    showWatchWarning();

  resize(1200, 800);
}

MainWindow::~MainWindow() {
  // Cancel a running address lookup before waiting for the workers: the
  // worker owns the cancel flag and only accesses this window via a QPointer,
  // so it no longer touches the destroyed window afterwards.
  if (m_geoCancel) {
    m_geoCancel->store(true, std::memory_order_relaxed);
  }
  if (m_activeIndexer) {
    m_activeIndexer->cancel();
  }
  // folder-watch-and-metadata-backup AC-5: the indexer is not auto-deleted by
  // the thread pool. Once waitForDone() reports that its run() returned, the
  // object is deleted here; otherwise the deferred delete of the finished
  // signal still owns it.
  if (QThreadPool::globalInstance()->waitForDone(3000) && m_activeIndexer) {
    delete m_activeIndexer;
    m_activeIndexer = nullptr;
  }
}

void MainWindow::setupDatabase() { DatabaseManager::instance().init(); }

void MainWindow::changeEvent(QEvent *event) {
  if (event->type() == QEvent::LanguageChange) {
    retranslateUi();
    // The thumbnails cache the translated placeholder text; drop them so the
    // next paint draws the new language.
    QPixmapCache::clear();
  }
  QMainWindow::changeEvent(event);
}

void MainWindow::setupUi() {
  // folder-watch-and-metadata-backup AC-1, AC-5: events are debounced before
  // they turn into scans; at most one scan runs at a time (see startNextScan).
  m_folderWatcher = new QFileSystemWatcher(this);
  connect(m_folderWatcher, &QFileSystemWatcher::directoryChanged, this,
          &MainWindow::onDirectoryChanged);
  m_watchTimer = new QTimer(this);
  m_watchTimer->setSingleShot(true);
  m_watchTimer->setInterval(1500);
  connect(m_watchTimer, &QTimer::timeout, this, &MainWindow::onWatchTimeout);

  m_splitter = new QSplitter(this);
  setCentralWidget(m_splitter);

  m_treeView = new QTreeView(this);
  m_folderModel = new QStandardItemModel(this);
  m_treeView->setModel(m_folderModel);
  m_treeView->setHeaderHidden(true);
  m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_treeView->setSelectionMode(QAbstractItemView::ExtendedSelection);
  m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_treeView, &QTreeView::customContextMenuRequested, this,
          &MainWindow::showFolderContextMenu);
  m_splitter->addWidget(m_treeView);

  m_galleryView = new QListView(this);
  m_galleryView->setViewMode(QListView::IconMode);
  m_galleryView->setResizeMode(QListView::Adjust);
  m_galleryView->setSpacing(10);
  m_galleryView->setUniformItemSizes(true);
  m_galleryView->setGridSize(QSize(280, 280));
  m_galleryView->setSelectionMode(QAbstractItemView::ExtendedSelection);

  m_galleryModel = new GalleryModel(this);
  m_galleryModel->clearFolder();

  m_galleryView->setModel(m_galleryModel);
  m_galleryView->setModelColumn(2);
  m_galleryView->setItemDelegate(new ThumbnailDelegate(this));

  m_splitter->addWidget(m_galleryView);
  m_splitter->setSizes(QList<int>{300, 900});

  connect(m_treeView, &QTreeView::clicked, this, &MainWindow::onFolderClicked);
  connect(m_galleryView, &QListView::doubleClicked, this,
          &MainWindow::onGalleryDoubleClicked);

  m_galleryView->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_galleryView, &QListView::customContextMenuRequested, this,
          &MainWindow::showContextMenu);
}

void MainWindow::createMenu() {
  // #ifdef __LINUX__
  menuBar()->setNativeMenuBar(false);
  // #else
  //     menuBar()->setNativeMenuBar(true);
  // #endif
  //  File
  fileMenu = menuBar()->addMenu(tr("&File"));
  openAct = fileMenu->addAction(tr("Open Folder..."));
  connect(openAct, &QAction::triggered, this, &MainWindow::openSrcFolder);
  openRecAct = fileMenu->addAction(tr("Open Folder (Recursive)..."));
  connect(openRecAct, &QAction::triggered, this,
          &MainWindow::openSrcFolderRekursive);

  fileMenu->addSeparator();
  exitAct = fileMenu->addAction(tr("Exit"));
  connect(exitAct, &QAction::triggered, this, &QWidget::close);

  // Settings
  settingsMenu = menuBar()->addMenu(tr("&Settings"));

  // Language Submenu unter Settings
  langMenu = settingsMenu->addMenu(tr("&Language"));
  actLangEn = langMenu->addAction("English");
  connect(actLangEn, &QAction::triggered, this, [this]() {
    qDebug() << "[Menu] Manually clicked on English";
    loadLanguage("en");
  });

  actLangDe = langMenu->addAction("Deutsch");
  connect(actLangDe, &QAction::triggered, this, [this]() {
    qDebug() << "[Menu] Manually clicked on German";
    loadLanguage("de");
  });

  geoUserAct = settingsMenu->addAction(tr("Configure GeoNames User..."));
  connect(geoUserAct, &QAction::triggered, this,
          &MainWindow::openSettingsDialog);

  // Regeocode-INI Pfad konfigurieren
  geocodingAct = settingsMenu->addAction(tr("Geocoding..."));
  connect(geocodingAct, &QAction::triggered, this,
          &MainWindow::showGeocodingConfigDialog);

  // Upload-URL konfigurieren
  setUploadUrlAct = settingsMenu->addAction(tr("Set upload URL..."));
  connect(setUploadUrlAct, &QAction::triggered, this, [this]() {
    bool ok = false;
    QString currentUrl = m_settings->value("Server/uploadUrl").toString();
    QString url = QInputDialog::getText(
        this, tr("Set upload URL"), tr("Enter the server upload URL:"),
        QLineEdit::Normal,
        currentUrl.isEmpty() ? "http://localhost:8080" : currentUrl, &ok);
    if (ok && !url.trimmed().isEmpty()) {
      m_settings->setValue("Server/uploadUrl", url.trimmed());
      QMessageBox::information(this, tr("Upload URL Set"),
                               tr("Upload URL set to:\n") + url.trimmed());
    }
  });

  settingsMenu->addSeparator();
  clearCacheAct = settingsMenu->addAction(tr("Clear Database Cache..."));
  connect(clearCacheAct, &QAction::triggered, this, [this]() {
    if (QMessageBox::question(
            this, tr("Clear Cache"),
            tr("Do you really want to clear the local image metadata cache?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No) == QMessageBox::Yes) {
      m_folderModel->removeRows(0, m_folderModel->rowCount());
      m_galleryModel->clearFolder();
      saveRootFolders({});
      // folder-watch-and-metadata-backup AC-6, AC-12: the cache clear also
      // stops watching every folder and drops the stored exclusions.
      m_excludedFolders.clear();
      saveExcludedFolders();
      m_pendingDirs.clear();
      // folder-watch-and-metadata-backup AC-6: the cache clear resets the
      // watcher limit warning as well.
      m_watchWarningShown = false;
      m_watchWarningPending = false;
      if (m_watchTimer)
        m_watchTimer->stop();
      unwatchPaths(m_watchedFolders.values());
      QPixmapCache::clear();
      runDbMaintenance([]() { return DatabaseManager::instance().clearDatabase(); },
                       tr("Database cache cleared."));
    }
  });

  // Metadata
  metaMenu = menuBar()->addMenu(tr("&Metadata"));
  metaAct = metaMenu->addAction(tr("Edit Default Metadata..."));
  connect(metaAct, &QAction::triggered, this,
          &MainWindow::showDefaultMetaWidget);
  metaMenu->addSeparator();
  writeCpAct = metaMenu->addAction(tr("Write default Copyright to selected"));
  connect(writeCpAct, &QAction::triggered, this,
          &MainWindow::writeDefaultCopyrightToSelection);
  writeGpsAct = metaMenu->addAction(tr("Write default GPS to selected"));
  connect(writeGpsAct, &QAction::triggered, this,
          &MainWindow::writeDefaultGpsToSelection);
  writeAllAct =
      metaMenu->addAction(tr("Write ALL default Metadata to selected"));
  connect(writeAllAct, &QAction::triggered, this,
          &MainWindow::writeAllDefaultsToSelection);
  metaMenu->addSeparator();
  geoLookupAct =
      metaMenu->addAction(tr("Address lookup for selected pictures"));
  connect(geoLookupAct, &QAction::triggered, this,
          &MainWindow::startGeoNamesLookup);
  metaMenu->addSeparator();
  restoreBackupAct = metaMenu->addAction(tr("Restore Backup..."));
  connect(restoreBackupAct, &QAction::triggered, this,
          &MainWindow::showRestoreBackupDialog);

  // Pictures
  picMenu = menuBar()->addMenu(tr("&Pictures"));
  viewMenu = picMenu->addMenu(tr("View Options"));
  actShowCopyright = viewMenu->addAction(tr("Display Copyright Owner"));
  actShowCopyright->setCheckable(true);
  actShowGps = viewMenu->addAction(tr("Display GPS Data"));
  actShowGps->setCheckable(true);
  // Map Action
  actViewMap = viewMenu->addAction(tr("Show selected on Map..."));
  connect(actViewMap, &QAction::triggered, this,
          &MainWindow::showMapForSelection);

  auto updateDelegate = [this]() {
    ThumbnailDelegate *del =
        qobject_cast<ThumbnailDelegate *>(m_galleryView->itemDelegate());
    if (del) {
      del->setShowCopyright(actShowCopyright->isChecked());
      del->setShowGps(actShowGps->isChecked());
      m_galleryView->viewport()->update();
    }
  };
  connect(actShowCopyright, &QAction::toggled, this, updateDelegate);
  connect(actShowGps, &QAction::toggled, this, updateDelegate);

  picMenu->addSeparator();
  webpMenu = picMenu->addMenu(tr("WebP Export"));
  actWebpOversize = webpMenu->addAction(tr("Increase too small pictures"));
  actWebpOversize->setCheckable(true);
  actWebpOversize->setChecked(true);
  actWebpOverwrite = webpMenu->addAction(tr("Overwrite existing WebP"));
  actWebpOverwrite->setCheckable(true);
  actWebpWatermark = webpMenu->addAction(tr("Watermark WebP"));
  actWebpWatermark->setCheckable(true);
  actWebpWatermark->setChecked(true);
  webpMenu->addSeparator();
  actWebpRename = webpMenu->addAction(tr("Rename Export to Timestamp"));
  actWebpRename->setCheckable(true);
  webpMenu->addSeparator();
  actExportWebp = webpMenu->addAction(tr("Export selected to all WebP sizes"));
  connect(actExportWebp, &QAction::triggered, this,
          &MainWindow::exportSelectedToWebP);

  avifMenu = picMenu->addMenu(tr("AVIF Export"));
  actAvifOversize = avifMenu->addAction(tr("Increase too small pictures"));
  actAvifOversize->setCheckable(true);
  actAvifOversize->setChecked(true);
  actAvifOverwrite = avifMenu->addAction(tr("Overwrite existing AVIF"));
  actAvifOverwrite->setCheckable(true);
  actAvifWatermark = avifMenu->addAction(tr("Watermark AVIF"));
  actAvifWatermark->setCheckable(true);
  actAvifWatermark->setChecked(true);
  avifMenu->addSeparator();
  actAvifRename = avifMenu->addAction(tr("Rename Export to Timestamp"));
  actAvifRename->setCheckable(true);
  avifMenu->addSeparator();
  actExportAvif = avifMenu->addAction(tr("Export selected to all AVIF sizes"));
  connect(actExportAvif, &QAction::triggered, this,
          &MainWindow::exportSelectedToAvif);

  QAction *uploadAct = picMenu->addAction(tr("Upload to Server..."));
  connect(uploadAct, &QAction::triggered, this,
          &MainWindow::uploadSelectedImages);

  picMenu->addSeparator();
  actSelectAll = picMenu->addAction(tr("Select all Pictures"));
  actSelectAll->setShortcut(QKeySequence::SelectAll);
  connect(actSelectAll, &QAction::triggered, this,
          &MainWindow::selectAllImages);
  actRename = picMenu->addAction(tr("Rename selected to Timestamp"));
  connect(actRename, &QAction::triggered, this,
          &MainWindow::renameSelectedImages);

  // Help
  helpMenu = menuBar()->addMenu(tr("&Help"));
  aboutAct = helpMenu->addAction(tr("&About"));
  connect(aboutAct, &QAction::triggered, this, &MainWindow::showAboutDialog);

  // menuBar()->show();
}

void MainWindow::retranslateUi() {
  setWindowTitle(tr("Desktop-Gallery"));

  fileMenu->setTitle(tr("&File"));
  openAct->setText(tr("Open Folder..."));
  openRecAct->setText(tr("Open Folder (Recursive)..."));
  exitAct->setText(tr("Exit"));

  settingsMenu->setTitle(tr("&Settings"));
  langMenu->setTitle(tr("&Language"));
  geoUserAct->setText(tr("Configure GeoNames User..."));
  clearCacheAct->setText(tr("Clear Database Cache..."));

  metaMenu->setTitle(tr("&Metadata"));
  metaAct->setText(tr("Edit Default Metadata..."));
  writeCpAct->setText(tr("Write default Copyright to selected"));
  writeGpsAct->setText(tr("Write default GPS to selected"));
  writeAllAct->setText(tr("Write ALL default Metadata to selected"));
  geoLookupAct->setText(
      tr("Address lookup for selected pictures (OpenStreetMap)"));
  restoreBackupAct->setText(tr("Restore Backup..."));

  picMenu->setTitle(tr("&Pictures"));
  viewMenu->setTitle(tr("View Options"));
  actShowCopyright->setText(tr("Display Copyright Owner"));
  actShowGps->setText(tr("Display GPS Data"));

  actViewMap->setText(tr("Show selected on Map..."));

  webpMenu->setTitle(tr("WebP Export"));
  actWebpOversize->setText(tr("Increase too small pictures"));
  actWebpOverwrite->setText(tr("Overwrite existing WebP"));
  actWebpWatermark->setText(tr("Watermark WebP"));
  actWebpRename->setText(tr("Rename Export to Timestamp"));
  actExportWebp->setText(tr("Export selected to all WebP sizes"));

  avifMenu->setTitle(tr("AVIF Export"));
  actAvifOversize->setText(tr("Increase too small pictures"));
  actAvifOverwrite->setText(tr("Overwrite existing AVIF"));
  actAvifWatermark->setText(tr("Watermark AVIF"));
  actAvifRename->setText(tr("Rename Export to Timestamp"));
  actExportAvif->setText(tr("Export selected to all AVIF sizes"));

  actSelectAll->setText(tr("Select all Pictures"));
  actRename->setText(tr("Rename selected to Timestamp"));

  helpMenu->setTitle(tr("&Help"));
  aboutAct->setText(tr("&About") + " " + QString::fromStdString(PROG_LONGNAME));

  if (m_folderModel)
    m_folderModel->setHorizontalHeaderLabels({tr("Folders")});
}

// --- LANGUAGE LOGIC ---

void MainWindow::loadLanguage(const QString &rLanguage) {
  // Debug Output: Who calls me with what?
  qDebug() << "[loadLanguage] Called with:" << rLanguage
           << " | Current:" << m_currLang;

  if (m_currLang != rLanguage) {
    m_currLang = rLanguage;
    QLocale locale = QLocale(m_currLang);
    QLocale::setDefault(locale);

    qApp->removeTranslator(&m_translator);
    qApp->removeTranslator(&m_translatorQt);

    QString langPath = QApplication::applicationDirPath() + "/i18n";
    if (!QFile::exists(langPath))
      langPath = ":/i18n";

    // Load Translator
    bool loadedApp =
        m_translator.load(QString("gallery_%1").arg(rLanguage), langPath);
    bool loadedQt =
        m_translatorQt.load(QString("qt_%1").arg(rLanguage), langPath);

    if (loadedApp)
      qApp->installTranslator(&m_translator);
    if (loadedQt)
      qApp->installTranslator(&m_translatorQt);

    qDebug() << "[loadLanguage] Translator Loaded? App:" << loadedApp
             << " Qt:" << loadedQt;

    m_statusLabel->setText(tr("Language changed to: ") + rLanguage.toUpper());

    if (m_settings) {
      m_settings->setValue("Language/current", rLanguage);
      m_settings->sync();
      qDebug() << "[loadLanguage] Saved in INI:" << rLanguage;
    }
  } else {
    qDebug() << "[loadLanguage] Language is already active, no change.";
  }
}

// ... (Restliche Funktionen: openSrcFolder, Events, Actions, etc. bleiben
// unverändert) ... Bitte den restlichen Code (Ordner, Events, Actions, About)
// aus der vorherigen Version beibehalten. Der Kürze halber hier nicht erneut
// eingefügt, da er sich nicht geändert hat.

// --- FOLDER LOGIC ---
void MainWindow::openSrcFolder() {
  QString dir = QFileDialog::getExistingDirectory(this, tr("Open Folder"),
                                                  QDir::homePath());
  if (dir.isEmpty())
    return;
  // folder-watch-and-metadata-backup AC-12: opening a folder removes the
  // exclusions at or below it, so the folder becomes visible again.
  removeExclusionsUnder(dir);
  addFolderToTree(dir, false);
  rememberRootFolder(dir, false);
  m_statusLabel->setText(tr("Scanning: ") + dir);
  enqueueScan(dir, false, true);
}

void MainWindow::openSrcFolderRekursive() {
  QString dir = QFileDialog::getExistingDirectory(
      this, tr("Open Folder (Recursive)"), QDir::homePath());
  if (dir.isEmpty())
    return;
  removeExclusionsUnder(dir);
  addFolderToTree(dir, true);
  rememberRootFolder(dir, true);
  m_statusLabel->setText(tr("Scanning recursively: ") + dir);
  enqueueScan(dir, true, true);
}

QList<MainWindow::RootFolder> MainWindow::loadRootFolders() const {
  QList<RootFolder> roots;
  const int size = m_settings->beginReadArray("Navigation/roots");
  for (int i = 0; i < size; ++i) {
    m_settings->setArrayIndex(i);
    RootFolder root;
    const QString path = m_settings->value("path").toString();
    root.path = path.isEmpty() ? QString() : normalizedPath(path);
    root.recursive = m_settings->value("recursive", false).toBool();
    if (!root.path.isEmpty())
      roots.append(root);
  }
  m_settings->endArray();
  return roots;
}

void MainWindow::saveRootFolders(const QList<RootFolder> &roots) {
  // navigation-persistence-and-safe-filter AC-1, AC-4: remove the old array
  // first, otherwise stale entries survive above the new length.
  m_settings->remove("Navigation/roots");
  m_settings->beginWriteArray("Navigation/roots", roots.size());
  for (int i = 0; i < roots.size(); ++i) {
    m_settings->setArrayIndex(i);
    m_settings->setValue("path", roots.at(i).path);
    m_settings->setValue("recursive", roots.at(i).recursive);
  }
  m_settings->endArray();
}

void MainWindow::rememberRootFolder(const QString &path, bool recursive) {
  const QString cleanPath = normalizedPath(path);
  QList<RootFolder> roots = loadRootFolders();
  for (RootFolder &root : roots) {
    if (root.path == cleanPath) {
      // navigation-persistence-and-safe-filter AC-2: update the mode but keep
      // the position of an existing entry.
      root.recursive = recursive;
      saveRootFolders(roots);
      return;
    }
  }
  roots.append({cleanPath, recursive});
  saveRootFolders(roots);
}

void MainWindow::forgetRootFolders(const QStringList &paths) {
  if (paths.isEmpty())
    return;
  QStringList normalized;
  for (const QString &path : paths)
    normalized.append(normalizedPath(path));
  QList<RootFolder> roots = loadRootFolders();
  QList<RootFolder> kept;
  for (const RootFolder &root : roots) {
    if (!normalized.contains(normalizedPath(root.path)))
      kept.append(root);
  }
  saveRootFolders(kept);
}

void MainWindow::restoreRootFolders() {
  const QList<RootFolder> roots = loadRootFolders();
  for (const RootFolder &root : roots) {
    // navigation-persistence-and-safe-filter AC-3: a saved folder that does
    // not exist is hidden but stays in the saved list.
    if (!QDir(root.path).exists())
      continue;
    addFolderToTree(root.path, root.recursive, false);
    // folder-watch-and-metadata-backup AC-4: scan the restored roots in the
    // background in the mode they were saved with; the UI stays usable.
    enqueueScan(root.path, root.recursive, false);
  }
}

QStringList MainWindow::loadExcludedFolders() const {
  QStringList result;
  // folder-watch-and-metadata-backup AC-12: exclusions are stored as a
  // QSettings array, like the navigation roots.
  const int size = m_settings->beginReadArray("Navigation/excluded");
  for (int i = 0; i < size; ++i) {
    m_settings->setArrayIndex(i);
    const QString path = m_settings->value("path").toString();
    if (!path.isEmpty())
      result.append(normalizedPath(path));
  }
  m_settings->endArray();
  return result;
}

void MainWindow::saveExcludedFolders() {
  // Remove the old array first, otherwise stale entries survive.
  m_settings->remove("Navigation/excluded");
  m_settings->beginWriteArray("Navigation/excluded",
                              static_cast<int>(m_excludedFolders.size()));
  for (int i = 0; i < m_excludedFolders.size(); ++i) {
    m_settings->setArrayIndex(i);
    m_settings->setValue("path", m_excludedFolders.at(i));
  }
  m_settings->endArray();
}

QString MainWindow::navigationRootFor(const QString &path) const {
  // The navigation root containing @p path is the deepest top-level entry
  // equal to or above it; an empty result means the path is not in the tree.
  const QString clean = normalizedPath(path);
  QString best;
  for (int row = 0; row < m_folderModel->rowCount(); ++row) {
    QStandardItem *rootItem = m_folderModel->item(row);
    if (!rootItem)
      continue;
    const QString root =
        normalizedPath(rootItem->data(Qt::UserRole).toString());
    if (root.isEmpty() || !isPathAtOrBelow(clean, root))
      continue;
    if (root.size() > best.size())
      best = root;
  }
  return best;
}

bool MainWindow::isExcluded(const QString &path) const {
  // folder-watch-and-metadata-backup AC-12: an exclusion E applies to a path P
  // only when P is at or below E and the navigation root containing P lies
  // above E. A root the user opened at or below E is therefore not excluded.
  const QString clean = normalizedPath(path);
  const QString root = navigationRootFor(clean);
  if (root.isEmpty())
    return false;
  for (const QString &folder : m_excludedFolders) {
    if (isPathAtOrBelow(root, folder))
      continue;
    if (isPathAtOrBelow(clean, folder))
      return true;
  }
  return false;
}

void MainWindow::removeExclusionsUnder(const QString &path) {
  const QString clean = normalizedPath(path);
  QStringList kept;
  for (const QString &folder : m_excludedFolders) {
    if (isPathAtOrBelow(folder, clean))
      continue;
    kept.append(folder);
  }
  if (kept.size() != m_excludedFolders.size()) {
    m_excludedFolders = kept;
    saveExcludedFolders();
  }
}

void MainWindow::enqueueScan(const QString &path, bool recursive, bool front) {
  const QString clean = normalizedPath(path);
  // folder-watch-and-metadata-backup AC-12: excluded folders are not scanned.
  if (isExcluded(clean))
    return;
  for (int i = 0; i < m_scanQueue.size(); ++i) {
    if (m_scanQueue.at(i).path != clean)
      continue;
    // A recursive entry covers a non-recursive one for the same folder.
    m_scanQueue[i].recursive = m_scanQueue.at(i).recursive || recursive;
    if (front)
      m_scanQueue.move(i, 0);
    startNextScan();
    return;
  }
  const ScanRequest request{clean, recursive};
  if (front)
    m_scanQueue.prepend(request);
  else
    m_scanQueue.append(request);
  startNextScan();
}

void MainWindow::startNextScan() {
  // folder-watch-and-metadata-backup AC-5: never run more than one indexer.
  if (m_activeIndexer)
    return;
  while (!m_scanQueue.isEmpty()) {
    const ScanRequest request = m_scanQueue.takeFirst();
    if (isExcluded(request.path))
      continue;
    // folder-watch-and-metadata-backup AC-12: the indexer only receives the
    // exclusions strictly below the scanned root. An exclusion above the root
    // belongs to the navigation root, not to this scan.
    QStringList exclusions;
    for (const QString &folder : m_excludedFolders) {
      if (folder != request.path && isPathAtOrBelow(folder, request.path))
        exclusions.append(folder);
    }
    ImageIndexer *indexer =
        new ImageIndexer(request.path, request.recursive, exclusions);
    m_activeIndexer = indexer;
    // folder-watch-and-metadata-backup AC-5: the indexer is a QObject of the
    // GUI thread and must not be deleted by the pool thread. The completion
    // handler clears the pointer first; the deferred delete follows it, so a
    // dangling pointer is never handed to cancel() or startNextScan().
    indexer->setAutoDelete(false);
    connect(
        indexer, &ImageIndexer::finished, this,
        [this, indexer]() {
          // Only a pointer that still names this indexer is cleared; the rest
          // of the completion handling runs after it.
          if (m_activeIndexer != indexer)
            return;
          m_activeIndexer = nullptr;
          onIndexerFinished();
        },
        Qt::QueuedConnection);
    connect(indexer, &ImageIndexer::finished, indexer, &QObject::deleteLater);
    connect(indexer, &ImageIndexer::filesChanged, this,
            &MainWindow::onFilesChanged);
    QThreadPool::globalInstance()->start(indexer);
    return;
  }
}

void MainWindow::clearScanQueue(const QStringList &paths) {
  if (paths.isEmpty()) {
    m_scanQueue.clear();
    m_pendingDirs.clear();
    return;
  }
  QStringList normalized;
  for (const QString &path : paths)
    normalized.append(normalizedPath(path));
  const auto isAffected = [&normalized](const QString &path) {
    for (const QString &folder : normalized) {
      if (path == folder)
        return true;
      const QString prefix = folder.endsWith('/') ? folder : folder + '/';
      if (path.startsWith(prefix))
        return true;
    }
    return false;
  };
  QList<ScanRequest> kept;
  for (const ScanRequest &request : m_scanQueue) {
    if (!isAffected(request.path))
      kept.append(request);
  }
  m_scanQueue = kept;
  QSet<QString> pending;
  for (const QString &dir : m_pendingDirs) {
    if (!isAffected(dir))
      pending.insert(dir);
  }
  m_pendingDirs = pending;
}

void MainWindow::watchFolder(const QString &path) {
  if (!m_folderWatcher)
    return;
  const QString cleanPath = normalizedPath(path);
  if (m_watchedFolders.contains(cleanPath))
    return;
  if (m_folderWatcher->addPath(cleanPath)) {
    m_watchedFolders.insert(cleanPath);
    return;
  }
  // folder-watch-and-metadata-backup AC-1, AC-6: a folder that cannot be
  // watched (for example because the inotify limit is reached) is logged once
  // and reported after the scan status; the application keeps running without
  // watching it.
  if (!m_watchWarningShown) {
    m_watchWarningShown = true;
    qWarning() << "[Watch] Cannot watch folder:" << cleanPath;
  }
  m_watchWarningPending = true;
}

void MainWindow::unwatchPaths(const QStringList &paths) {
  // folder-watch-and-metadata-backup AC-6: without a watcher there is nothing
  // to remove; removePaths() is only called with a non-empty list and the
  // watched set stays in step with the watcher.
  if (!m_folderWatcher)
    return;
  QStringList toRemove;
  for (const QString &path : paths) {
    const QString cleanPath = normalizedPath(path);
    if (m_watchedFolders.remove(cleanPath))
      toRemove.append(cleanPath);
  }
  if (!toRemove.isEmpty())
    m_folderWatcher->removePaths(toRemove);
}

void MainWindow::showWatchWarning() {
  if (!m_watchWarningPending)
    return;
  m_watchWarningPending = false;
  m_statusLabel->setText(
      tr("Folder monitoring is limited: some folders are not watched."));
}

QStringList MainWindow::subtreePaths(QStandardItem *item) const {
  QStringList paths;
  if (!item)
    return paths;
  const QString path = item->data(Qt::UserRole).toString();
  if (!path.isEmpty())
    paths.append(normalizedPath(path));
  for (int row = 0; row < item->rowCount(); ++row)
    paths.append(subtreePaths(item->child(row)));
  return paths;
}

QStandardItem *MainWindow::findFolderItem(const QString &path) const {
  const QString cleanPath = normalizedPath(path);
  std::function<QStandardItem *(QStandardItem *, const QString &)> find =
      [&find](QStandardItem *parent, const QString &target)
      -> QStandardItem * {
    if (!parent)
      return nullptr;
    for (int row = 0; row < parent->rowCount(); ++row) {
      QStandardItem *child = parent->child(row);
      if (!child)
        continue;
      if (normalizedPath(child->data(Qt::UserRole).toString()) == target)
        return child;
      if (QStandardItem *found = find(child, target))
        return found;
    }
    return nullptr;
  };
  for (int row = 0; row < m_folderModel->rowCount(); ++row) {
    QStandardItem *root = m_folderModel->item(row);
    if (!root)
      continue;
    if (normalizedPath(root->data(Qt::UserRole).toString()) == cleanPath)
      return root;
    if (QStandardItem *found = find(root, cleanPath))
      return found;
  }
  return nullptr;
}

void MainWindow::syncWatchedChildren(const QString &path) {
  const QString cleanPath = normalizedPath(path);
  QStandardItem *item = findFolderItem(cleanPath);
  if (!item)
    return;
  // Only a recursive root keeps its visible subtree in sync with the disk.
  bool recursiveSubtree = false;
  for (QStandardItem *current = item; current;
       current = current->parent()) {
    if (current->data(kRecursiveRole).toBool()) {
      recursiveSubtree = true;
      break;
    }
  }
  if (!recursiveSubtree)
    return;

  QSet<QString> diskDirs;
  QDir dir(cleanPath);
  dir.setFilter(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
  for (const QFileInfo &entry : dir.entryInfoList()) {
    const QString childPath = normalizedPath(entry.absoluteFilePath());
    if (!isExcluded(childPath))
      diskDirs.insert(childPath);
  }

  QHash<QString, QStandardItem *> known;
  for (int row = 0; row < item->rowCount(); ++row) {
    QStandardItem *child = item->child(row);
    if (!child)
      continue;
    known.insert(normalizedPath(child->data(Qt::UserRole).toString()), child);
  }

  QFileIconProvider iconProvider;
  for (const QString &childPath : diskDirs) {
    if (known.contains(childPath))
      continue;
    QStandardItem *subItem = new QStandardItem(
        iconProvider.icon(QFileIconProvider::Folder),
        QFileInfo(childPath).fileName());
    subItem->setData(childPath, Qt::UserRole);
    item->appendRow(subItem);
    watchFolder(childPath);
    addSubfoldersRecursively(childPath, subItem);
    // folder-watch-and-metadata-backup AC-1, AC-3: a newly appeared subfolder
    // is indexed recursively, so its images show up without opening it.
    enqueueScan(childPath, true, false);
  }

  for (auto it = known.constBegin(); it != known.constEnd(); ++it) {
    if (diskDirs.contains(it.key()))
      continue;
    unwatchPaths(subtreePaths(it.value()));
    item->removeRow(it.value()->row());
    // folder-watch-and-metadata-backup AC-3: a vanished subtree still has rows
    // for its nested folders in the database. A recursive scan of the vanished
    // path sees no files and deletes them.
    enqueueScan(it.key(), true, false);
  }
}

void MainWindow::addFolderToTree(const QString &path, bool recursive,
                                 bool select) {
  QDir dir(path);
  if (!dir.exists())
    return;
  const QString cleanPath = normalizedPath(path);

  // navigation-persistence-and-safe-filter AC-2: an existing root entry is
  // replaced at its position instead of being appended twice.
  int insertRow = m_folderModel->rowCount();
  for (int row = 0; row < m_folderModel->rowCount(); ++row) {
    QStandardItem *entry = m_folderModel->item(row);
    if (entry && normalizedPath(entry->data(Qt::UserRole).toString()) ==
                     cleanPath) {
      insertRow = row;
      unwatchPaths(subtreePaths(entry));
      m_folderModel->removeRow(row);
      break;
    }
  }

  QFileIconProvider iconProvider;
  QStandardItem *rootItem = new QStandardItem(
      iconProvider.icon(QFileIconProvider::Folder), dir.dirName());
  rootItem->setData(cleanPath, Qt::UserRole);
  rootItem->setData(recursive, kRecursiveRole);
  m_folderModel->insertRow(insertRow, rootItem);
  // folder-watch-and-metadata-backup AC-1: every folder of the tree is
  // watched; a recursive root is filled and watched recursively.
  watchFolder(cleanPath);
  if (recursive)
    addSubfoldersRecursively(path, rootItem);
  m_treeView->expand(rootItem->index());
  if (select) {
    m_treeView->setCurrentIndex(rootItem->index());
    onFolderClicked(rootItem->index());
  }
}

void MainWindow::addSubfoldersRecursively(const QString &path,
                                          QStandardItem *parentItem) {
  QDir dir(path);
  QFileIconProvider iconProvider;
  dir.setFilter(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
  for (const QFileInfo &entry : dir.entryInfoList()) {
    const QString childPath = normalizedPath(entry.absoluteFilePath());
    // folder-watch-and-metadata-backup AC-12: removed subfolders stay hidden.
    if (isExcluded(childPath))
      continue;
    QStandardItem *subItem = new QStandardItem(
        iconProvider.icon(QFileIconProvider::Folder), entry.fileName());
    subItem->setData(childPath, Qt::UserRole);
    subItem->setData(false, kRecursiveRole);
    parentItem->appendRow(subItem);
    watchFolder(childPath);
    addSubfoldersRecursively(childPath, subItem);
  }
}

void MainWindow::onFolderClicked(const QModelIndex &index) {
  QString rawPath = index.data(Qt::UserRole).toString();
  if (rawPath.isEmpty())
    return;
  QString path = QDir::cleanPath(rawPath);
  m_statusLabel->setText(tr("Selected: ") + path);
  m_galleryModel->setFolder(path);
}

void MainWindow::showFolderContextMenu(const QPoint &pos) {
  const QModelIndex index = m_treeView->indexAt(pos);
  if (!index.isValid())
    return;
  if (!m_treeView->selectionModel()->isSelected(index))
    m_treeView->setCurrentIndex(index);

  QMenu contextMenu(this);
  QAction *removeAct = contextMenu.addAction(tr("Remove Album..."));
  connect(removeAct, &QAction::triggered, this,
          &MainWindow::removeSelectedAlbums);
  contextMenu.exec(m_treeView->viewport()->mapToGlobal(pos));
}

void MainWindow::removeSelectedAlbums() {
  const QModelIndexList selected =
      m_treeView->selectionModel()->selectedIndexes();
  if (selected.isEmpty())
    return;

  // Keep only top-most selected items; descendants are removed with them.
  const auto hasSelectedAncestor = [&selected](const QModelIndex &index) {
    for (QModelIndex p = index.parent(); p.isValid(); p = p.parent()) {
      if (selected.contains(p))
        return true;
    }
    return false;
  };
  QList<QPersistentModelIndex> albums;
  QStringList paths;
  QStringList rootPaths;
  QStringList exclusions;
  for (const QModelIndex &index : selected) {
    if (hasSelectedAncestor(index))
      continue;
    albums.append(index);
    const QString path =
        normalizedPath(index.data(Qt::UserRole).toString());
    paths.append(path);
    // navigation-persistence-and-safe-filter AC-4: only removed root entries
    // are forgotten from the saved navigation list.
    if (!index.parent().isValid())
      rootPaths.append(path);
    else
      // folder-watch-and-metadata-backup AC-12: removed subfolders of a
      // recursive root stay excluded across restarts.
      exclusions.append(path);
  }

  if (QMessageBox::question(
          this, tr("Remove Album"),
          tr("Do you really want to remove %n album(s) including all "
             "subfolders from the navigation and the database?\n"
             "Files on disk are not deleted.",
             "", static_cast<int>(albums.size())),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::No) != QMessageBox::Yes)
    return;

  // Empty the gallery if the displayed folder is part of a removed album.
  const QModelIndex current = m_treeView->currentIndex();
  for (QModelIndex i = current; i.isValid(); i = i.parent()) {
    if (albums.contains(QPersistentModelIndex(i))) {
      m_galleryModel->clearFolder();
      break;
    }
  }

  bool exclusionsChanged = false;
  for (const QString &path : exclusions) {
    if (isExcluded(path))
      continue;
    m_excludedFolders.append(path);
    exclusionsChanged = true;
  }
  if (exclusionsChanged)
    saveExcludedFolders();

  for (const QPersistentModelIndex &album : albums) {
    if (!album.isValid())
      continue;
    // folder-watch-and-metadata-backup AC-6: stop watching the removed
    // subtree before its tree entries disappear.
    unwatchPaths(subtreePaths(m_folderModel->itemFromIndex(album)));
    m_folderModel->removeRow(album.row(), album.parent());
  }

  forgetRootFolders(rootPaths);

  runDbMaintenance(
      [paths]() { return DatabaseManager::instance().deleteFolders(paths); },
      tr("Album removed."), paths);
}

void MainWindow::runDbMaintenance(std::function<bool()> job,
                                  const QString &doneMessage,
                                  const QStringList &affectedPaths) {
  if (m_activeIndexer) {
    m_activeIndexer->cancel();
  }
  // folder-watch-and-metadata-backup AC-6: discard the queued scans of the
  // affected folders. An empty list (cache clear) discards all of them.
  clearScanQueue(affectedPaths);
  m_statusLabel->setText(tr("Updating database..."));
  QtConcurrent::run(std::move(job))
      .then(this, [this, doneMessage](bool ok) {
        m_galleryModel->select();
        m_statusLabel->setText(ok ? doneMessage
                                  : tr("Database update failed."));
      });
}

void MainWindow::onGalleryDoubleClicked(const QModelIndex &index) {
  QModelIndex pathIndex = m_galleryModel->index(index.row(), 1);
  QString filePath = pathIndex.data().toString();
  if (filePath.isEmpty())
    return;
  PictureWidget *viewer = new PictureWidget();
  viewer->setImage(filePath);
  viewer->setAttribute(Qt::WA_DeleteOnClose);
  connect(viewer, &PictureWidget::imageChanged, this,
          &MainWindow::onImageChanged);
  viewer->show();
}

void MainWindow::onIndexerFinished() {
  m_galleryModel->select();
  // folder-watch-and-metadata-backup AC-5: report completion only when no
  // further scan is queued; the next one starts right below.
  if (m_scanQueue.isEmpty()) {
    m_statusLabel->setText(tr("Scan complete."));
    // The watcher limit warning is shown after the scan status, so it is not
    // overwritten immediately.
    showWatchWarning();
  }
  startNextScan();
}

void MainWindow::onFilesChanged(const QStringList &paths) {
  // folder-watch-and-metadata-backup AC-2: a changed file gets a fresh
  // preview; the gallery reload follows in onIndexerFinished().
  for (const QString &path : paths)
    QPixmapCache::remove("thumb_" + path);
}

void MainWindow::onDirectoryChanged(const QString &path) {
  const QString cleanPath = normalizedPath(path);
  if (isExcluded(cleanPath))
    return;
  // folder-watch-and-metadata-backup AC-5: debounce a burst of file system
  // events into one scan per folder.
  m_pendingDirs.insert(cleanPath);
  if (m_watchTimer)
    m_watchTimer->start();
}

void MainWindow::onWatchTimeout() {
  const QSet<QString> pending = m_pendingDirs;
  m_pendingDirs.clear();
  for (const QString &path : pending) {
    if (isExcluded(path))
      continue;
    if (QDir(path).exists()) {
      syncWatchedChildren(path);
      enqueueScan(path, false, false);
    } else {
      // folder-watch-and-metadata-backup AC-3: a vanished folder that is a
      // recursive root is scanned recursively, so the rows of its whole
      // subtree are deleted.
      const QStandardItem *item = findFolderItem(path);
      const bool recursive = item && item->data(kRecursiveRole).toBool();
      enqueueScan(path, recursive, false);
    }
  }
}

void MainWindow::onImageChanged(const QString &path) {
  QPixmapCache::remove("thumb_" + path);
  Photo p(path);
  const auto summary = p.readSummary();
  // navigation-persistence-and-safe-filter AC-6: write the edited summary with
  // a bound UPDATE and then refresh the gallery from the database.
  if (!DatabaseManager::instance().updateSummary(path, summary.copyright,
                                                 summary.gpsDecimal)) {
    qWarning() << "[DB] updateSummary failed for" << path;
  }
  m_galleryModel->select();
}

QString MainWindow::backupRoot() const {
  return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
         "/backups";
}

std::optional<MetadataBackup>
MainWindow::createBackup(MetadataBackup::Operation op) {
  // folder-watch-and-metadata-backup AC-7: the backup is created on the GUI
  // thread before the worker starts; a failure prevents the operation.
  auto result = MetadataBackup::begin(op, backupRoot());
  if (!result) {
    QMessageBox::warning(
        this, tr("Backup"),
        tr("The backup could not be created:\n%1").arg(result.error()));
    return std::nullopt;
  }
  return std::move(*result);
}

void MainWindow::showRestoreBackupDialog() {
  RestoreBackupDialog dialog(backupRoot(), this);
  if (dialog.exec() != QDialog::Accepted)
    return;
  const QString dir = dialog.selectedBackupDir();
  if (!dir.isEmpty())
    restoreBackup(dir);
}

void MainWindow::restoreBackup(const QString &backupDir) {
  // folder-watch-and-metadata-backup AC-11: restoring runs off the GUI thread
  // through QtConcurrent; the window stays responsive.
  m_statusLabel->setText(tr("Restoring backup..."));
  QtConcurrent::run(
      [backupDir]() { return MetadataBackup::restore(backupDir); })
      .then(this, [this](MetadataBackup::RestoreResult result) {
        if (!result.error.isEmpty()) {
          m_statusLabel->setText(tr("Restore failed."));
          QMessageBox::warning(
              this, tr("Restore Backup"),
              tr("The backup could not be restored:\n%1").arg(result.error));
          return;
        }
        QStringList folders;
        for (const QString &path : result.changedPaths) {
          QPixmapCache::remove("thumb_" + path);
          const QString folder =
              normalizedPath(QFileInfo(path).absolutePath());
          if (!folders.contains(folder))
            folders.append(folder);
        }
        // folder-watch-and-metadata-backup AC-9: rescan the affected folders
        // non-recursively so the database and the gallery show the restored
        // metadata and names.
        for (const QString &folder : folders)
          enqueueScan(folder, false, false);
        m_galleryModel->select();
        m_statusLabel->setText(tr("Restore finished."));
        if (result.skipped.isEmpty()) {
          QMessageBox::information(this, tr("Restore Backup"),
                                   tr("Restored %1 files.")
                                       .arg(result.restored));
        } else {
          QMessageBox::warning(
              this, tr("Restore Backup"),
              tr("Restored %1 files.\nSkipped %2 files:\n%3")
                  .arg(result.restored)
                  .arg(result.skipped.size())
                  .arg(result.skipped.join('\n')));
        }
      });
}

void MainWindow::selectAllImages() {
  m_galleryView->selectAll();
  QSet<int> rows;
  for (const QModelIndex &idx :
       m_galleryView->selectionModel()->selectedIndexes()) {
    rows.insert(idx.row());
  }
  m_statusLabel->setText(tr("Selected %1 images.").arg(rows.size()));
}

namespace {
struct RenamedItem {
  QString oldPath;
  QString newPath;
  QString newFileName;
};

struct UpdatedMetaItem {
  QString path;
  QString copyright;
  QString gpsDecimal;
  qint64 fileSize{0};
  qint64 fileMtime{0};
};
} // namespace

void MainWindow::renameSelectedImages() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty()) {
    QMessageBox::information(this, tr("Rename"), tr("No images selected."));
    return;
  }
  const auto backupOpt = createBackup(MetadataBackup::Operation::Rename);
  if (!backupOpt)
    return;
  m_statusLabel->setText(tr("Renaming %1 images...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);

  (void)QtConcurrent::run([safeThis, files,
                           backup = *backupOpt]() mutable {
    QVector<RenamedItem> renamed;
    renamed.reserve(files.size());
    int failed = 0;

    for (const QString &oldPath : files) {
      Photo p(oldPath);
      auto [success, newPath] = p.renameImageToTimestamp();
      if (!success) {
        failed++;
        continue;
      }
      // folder-watch-and-metadata-backup AC-7: a rename without a manifest
      // entry cannot be undone, so it is reverted and counted as failed.
      if (newPath != oldPath && !backup.recordRename(oldPath, newPath)) {
        // image-formats-heic AC-7: the sidecar moved with the image, so the
        // rollback has to move it back as well.
        if (!QFile::rename(newPath, oldPath)) {
          qWarning() << "[Backup] Cannot rename back:" << newPath;
        } else {
          const QString newSidecar = ImageFormats::sidecarPath(newPath);
          const QString oldSidecar = ImageFormats::sidecarPath(oldPath);
          if (QFile::exists(newSidecar) &&
              !QFile::rename(newSidecar, oldSidecar))
            qWarning() << "[Backup] Cannot move the sidecar back:" << newSidecar;
        }
        failed++;
        continue;
      }
      renamed.push_back({oldPath, newPath, QFileInfo(newPath).fileName()});
    }

    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [safeThis, renamed = std::move(renamed), failed]() {
          if (!safeThis)
            return;

          int count = 0;
          int dbFailed = failed;
          QSqlDatabase &db = DatabaseManager::instance().getDb();
          db.transaction();
          QSqlQuery query(db);
          query.prepare(
              "UPDATE images SET path = ?, filename = ? WHERE path = ?");
          for (const auto &item : renamed) {
            query.addBindValue(item.newPath);
            query.addBindValue(item.newFileName);
            query.addBindValue(item.oldPath);
            if (query.exec()) {
              count++;
              QPixmapCache::remove("thumb_" + item.oldPath);
            } else {
              dbFailed++;
            }
          }
          db.commit();

          if (count > 0) {
            safeThis->m_statusLabel->setText(
                safeThis->tr("Renamed %1 images.").arg(count));
            safeThis->m_galleryModel->select();
          }
          if (dbFailed > 0) {
            QMessageBox::warning(safeThis, safeThis->tr("Rename Results"),
                                 safeThis->tr("Renamed: %1\nFailed: %2")
                                     .arg(count)
                                     .arg(dbFailed));
          }
        },
        Qt::QueuedConnection);
  });
}

void MainWindow::writeDefaultCopyrightToSelection() {
  RzMetadata::DefaultMetaStruct cpMeta;
  auto filter = [](const QHash<QString, QString> &source,
                   QHash<QString, QString> &target) {
    QHashIterator<QString, QString> i(source);
    while (i.hasNext()) {
      i.next();
      QString k = i.key().toLower();
      if (k.contains("copyright") || k.contains("rights") ||
          k.contains("artist") || k.contains("creator") || k.contains("byline"))
        target.insert(i.key(), i.value());
    }
  };
  filter(defaultMeta.exifDefault, cpMeta.exifDefault);
  filter(defaultMeta.iptcDefault, cpMeta.iptcDefault);
  filter(defaultMeta.xmpDefault, cpMeta.xmpDefault);
  if (cpMeta.exifDefault.isEmpty() && cpMeta.iptcDefault.isEmpty() &&
      cpMeta.xmpDefault.isEmpty()) {
    QMessageBox::information(this, tr("Metadata"),
                             tr("No Default Copyright data set."));
    return;
  }
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty())
    return;
  const auto backupOpt =
      createBackup(MetadataBackup::Operation::DefaultCopyright);
  if (!backupOpt)
    return;

  m_statusLabel->setText(
      tr("Writing default Copyright to %1 images...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);

  (void)QtConcurrent::run([safeThis, files, cpMeta,
                           backup = *backupOpt]() mutable {
    QVector<UpdatedMetaItem> updated;
    updated.reserve(files.size());
    int failed = 0;
    for (const QString &path : files) {
      // folder-watch-and-metadata-backup AC-7: a file whose backup fails is
      // skipped unchanged and counted as failed.
      if (!backup.backupMetadata(path)) {
        failed++;
        continue;
      }
      Photo p(path);
      if (p.writeAllMetadata(cpMeta)) {
        const auto summary = p.readSummary();
        QFileInfo fi(path);
        updated.push_back({path, summary.copyright, summary.gpsDecimal,
                           fi.size(), ImageFormats::fileMtime(path)});
      }
    }
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [safeThis, updated = std::move(updated), failed]() {
          if (!safeThis)
            return;
          QSqlDatabase &db = DatabaseManager::instance().getDb();
          db.transaction();
          QSqlQuery query(db);
          query.prepare("UPDATE images SET copyright = ?, gps_decimal = ?, "
                        "file_size = ?, file_mtime = ? WHERE path = ?");
          for (const auto &item : updated) {
            query.addBindValue(item.copyright);
            query.addBindValue(item.gpsDecimal);
            query.addBindValue(item.fileSize);
            query.addBindValue(item.fileMtime);
            query.addBindValue(item.path);
            query.exec();
          }
          db.commit();
          safeThis->m_galleryModel->select();
          safeThis->m_statusLabel->setText(
              safeThis->tr("Updated Copyright in %1 images.")
                  .arg(updated.size()));
          if (failed > 0) {
            QMessageBox::warning(
                safeThis, safeThis->tr("Backup Results"),
                safeThis->tr("Updated: %1\nSkipped (backup failed): %2")
                    .arg(updated.size())
                    .arg(failed));
          }
        },
        Qt::QueuedConnection);
  });
}

void MainWindow::writeDefaultGpsToSelection() {
  RzMetadata::DefaultMetaStruct gpsMeta;
  QHashIterator<QString, QString> i(defaultMeta.exifDefault);
  while (i.hasNext()) {
    i.next();
    if (i.key().startsWith("Exif.GPSInfo"))
      gpsMeta.exifDefault.insert(i.key(), i.value());
  }
  if (gpsMeta.exifDefault.isEmpty()) {
    QMessageBox::information(this, tr("Metadata"),
                             tr("No Default GPS data set."));
    return;
  }
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty())
    return;
  const auto backupOpt = createBackup(MetadataBackup::Operation::DefaultGps);
  if (!backupOpt)
    return;

  m_statusLabel->setText(
      tr("Writing default GPS to %1 images...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);

  (void)QtConcurrent::run([safeThis, files, gpsMeta,
                           backup = *backupOpt]() mutable {
    QVector<UpdatedMetaItem> updated;
    updated.reserve(files.size());
    int failed = 0;
    for (const QString &path : files) {
      // folder-watch-and-metadata-backup AC-7: a file whose backup fails is
      // skipped unchanged and counted as failed.
      if (!backup.backupMetadata(path)) {
        failed++;
        continue;
      }
      Photo p(path);
      if (p.writeAllMetadata(gpsMeta)) {
        const auto summary = p.readSummary();
        QFileInfo fi(path);
        updated.push_back({path, summary.copyright, summary.gpsDecimal,
                           fi.size(), ImageFormats::fileMtime(path)});
      }
    }
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [safeThis, updated = std::move(updated), failed]() {
          if (!safeThis)
            return;
          QSqlDatabase &db = DatabaseManager::instance().getDb();
          db.transaction();
          QSqlQuery query(db);
          query.prepare("UPDATE images SET copyright = ?, gps_decimal = ?, "
                        "file_size = ?, file_mtime = ? WHERE path = ?");
          for (const auto &item : updated) {
            query.addBindValue(item.copyright);
            query.addBindValue(item.gpsDecimal);
            query.addBindValue(item.fileSize);
            query.addBindValue(item.fileMtime);
            query.addBindValue(item.path);
            query.exec();
          }
          db.commit();
          safeThis->m_galleryModel->select();
          safeThis->m_statusLabel->setText(
              safeThis->tr("Updated GPS in %1 images.").arg(updated.size()));
          if (failed > 0) {
            QMessageBox::warning(
                safeThis, safeThis->tr("Backup Results"),
                safeThis->tr("Updated: %1\nSkipped (backup failed): %2")
                    .arg(updated.size())
                    .arg(failed));
          }
        },
        Qt::QueuedConnection);
  });
}

void MainWindow::writeAllDefaultsToSelection() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty())
    return;
  const auto backupOpt = createBackup(MetadataBackup::Operation::DefaultAll);
  if (!backupOpt)
    return;

  RzMetadata::DefaultMetaStruct allMeta = defaultMeta;
  m_statusLabel->setText(
      tr("Writing default Metadata to %1 images...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);

  (void)QtConcurrent::run([safeThis, files, allMeta,
                           backup = *backupOpt]() mutable {
    QVector<UpdatedMetaItem> updated;
    updated.reserve(files.size());
    int failed = 0;
    for (const QString &path : files) {
      // folder-watch-and-metadata-backup AC-7: a file whose backup fails is
      // skipped unchanged and counted as failed.
      if (!backup.backupMetadata(path)) {
        failed++;
        continue;
      }
      Photo p(path);
      if (p.writeAllMetadata(allMeta)) {
        const auto summary = p.readSummary();
        QFileInfo fi(path);
        updated.push_back({path, summary.copyright, summary.gpsDecimal,
                           fi.size(), ImageFormats::fileMtime(path)});
      }
    }
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [safeThis, updated = std::move(updated), failed]() {
          if (!safeThis)
            return;
          QSqlDatabase &db = DatabaseManager::instance().getDb();
          db.transaction();
          QSqlQuery query(db);
          query.prepare("UPDATE images SET copyright = ?, gps_decimal = ?, "
                        "file_size = ?, file_mtime = ? WHERE path = ?");
          for (const auto &item : updated) {
            query.addBindValue(item.copyright);
            query.addBindValue(item.gpsDecimal);
            query.addBindValue(item.fileSize);
            query.addBindValue(item.fileMtime);
            query.addBindValue(item.path);
            query.exec();
          }
          db.commit();
          safeThis->m_galleryModel->select();
          safeThis->m_statusLabel->setText(
              safeThis->tr("Updated Metadata in %1 images.")
                  .arg(updated.size()));
          if (failed > 0) {
            QMessageBox::warning(
                safeThis, safeThis->tr("Backup Results"),
                safeThis->tr("Updated: %1\nSkipped (backup failed): %2")
                    .arg(updated.size())
                    .arg(failed));
          }
        },
        Qt::QueuedConnection);
  });
}

void MainWindow::setCopyrightAsDefaultFromCurrent() {
  QModelIndex idx = m_galleryView->currentIndex();
  if (!idx.isValid())
    return;
  Photo p(m_galleryModel->index(idx.row(), 1).data().toString());
  int found = 0;
  auto readAndSet = [&](const QMap<QString, QString> &keysToCheck,
                        QHash<QString, QString> &target) {
    QMapIterator<QString, QString> i(keysToCheck);
    while (i.hasNext()) {
      i.next();
      QString k = i.key();
      QString kLow = k.toLower();
      if (kLow.contains("copyright") || kLow.contains("rights") ||
          kLow.contains("artist") || kLow.contains("creator") ||
          kLow.contains("byline")) {
        QString val = p.getRawTagValue(k);
        if (!val.isEmpty()) {
          target[k] = val;
          found++;
        }
      }
    }
  };
  readAndSet(RzMetadata::exifDefaultTagsList, defaultMeta.exifDefault);
  readAndSet(RzMetadata::iptcDefaultTagsList, defaultMeta.iptcDefault);
  readAndSet(RzMetadata::xmpDefaultTagsList, defaultMeta.xmpDefault);
  if (found > 0) {
    synchronizeMetaStruct(defaultMeta);
    QMessageBox::information(
        this, tr("Defaults Set"),
        tr("Loaded %1 copyright tags (synced).").arg(found));
    showDefaultMetaWidget();
  } else
    QMessageBox::warning(this, tr("Defaults"),
                         tr("No copyright information found."));
}

void MainWindow::setGpsAsDefaultFromCurrent() {
  QModelIndex idx = m_galleryView->currentIndex();
  if (!idx.isValid())
    return;
  Photo p(m_galleryModel->index(idx.row(), 1).data().toString());
  QStringList gpsTags = {
      "Exif.GPSInfo.GPSLatitude",  "Exif.GPSInfo.GPSLatitudeRef",
      "Exif.GPSInfo.GPSLongitude", "Exif.GPSInfo.GPSLongitudeRef",
      "Exif.GPSInfo.GPSAltitude",  "Exif.GPSInfo.GPSAltitudeRef",
      "Exif.GPSInfo.GPSMapDatum"};
  int found = 0;
  for (const QString &tag : gpsTags) {
    QString val = p.getRawTagValue(tag);
    if (!val.isEmpty()) {
      defaultMeta.exifDefault[tag] = val;
      found++;
    }
  }
  if (found > 0) {
    QMessageBox::information(this, tr("Defaults Set"),
                             tr("Loaded GPS coordinates."));
    showDefaultMetaWidget();
  } else
    QMessageBox::warning(this, tr("Defaults"), tr("No GPS data found."));
}

void MainWindow::setAllAsDefaultFromCurrent() {
  QModelIndex idx = m_galleryView->currentIndex();
  if (!idx.isValid())
    return;
  Photo p(m_galleryModel->index(idx.row(), 1).data().toString());
  auto readAll = [&](const QMap<QString, QString> &keysList,
                     QHash<QString, QString> &target) {
    QMapIterator<QString, QString> i(keysList);
    while (i.hasNext()) {
      i.next();
      QString val = p.getRawTagValue(i.key());
      if (!val.isEmpty())
        target[i.key()] = val;
    }
  };
  readAll(RzMetadata::exifDefaultTagsList, defaultMeta.exifDefault);
  readAll(RzMetadata::iptcDefaultTagsList, defaultMeta.iptcDefault);
  readAll(RzMetadata::xmpDefaultTagsList, defaultMeta.xmpDefault);
  setGpsAsDefaultFromCurrent();
  synchronizeMetaStruct(defaultMeta);
  QMessageBox::information(this, tr("Defaults Set"),
                           tr("Loaded metadata tags."));
  showDefaultMetaWidget();
}

void MainWindow::updateDbMetadata(const QString &path) {
  Photo p(path);
  const auto summary = p.readSummary();
  const QString &cp = summary.copyright;
  const QString &gps = summary.gpsDecimal;
  QFileInfo fi(path);
  QSqlQuery query(DatabaseManager::instance().getDb());
  query.prepare("UPDATE images SET copyright = ?, gps_decimal = ?, file_size = "
                "?, file_mtime = ? WHERE path = ?");
  query.addBindValue(cp);
  query.addBindValue(gps);
  query.addBindValue(fi.size());
  query.addBindValue(ImageFormats::fileMtime(path));
  query.addBindValue(path);
  query.exec();
}

void MainWindow::openSettingsDialog() {
  QMessageBox::information(
      this, tr("Settings"),
      tr("OpenStreetMap Nominatim is used.\nNo configuration required."));
}

void MainWindow::startGeoNamesLookup() {
  // Only one lookup at a time: m_geoCancel is set while a lookup runs.
  if (m_geoCancel) {
    m_statusLabel->setText(tr("A lookup is already running."));
    return;
  }
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty())
    return;
  // AC-6: claim the lookup slot before any dialog or worker starts, so a
  // second lookup cannot begin while this one is still preparing.
  m_geoCancel = std::make_shared<std::atomic<bool>>(false);
  m_geoLookupQueue.clear();
  for (const QString &f : files)
    m_geoLookupQueue.enqueue(f);
  m_geoTotalCount = files.size();
  m_statusLabel->setText(
      tr("Starting geocoding lookup for %1 images...").arg(m_geoTotalCount));

  // Session configuration already decrypted
  if (!m_regeocodeIni.isEmpty()) {
    processNextRegeocodeLookup(m_regeocodeIni);
    return;
  }

  // Encrypted configuration known: ask for the password once per session
  if (!m_regeocodeConfigPath.isEmpty() &&
      QFile::exists(m_regeocodeConfigPath)) {
    QString password;
    if (!GeocodingConfigDialog::askPassword(this, m_regeocodeConfigPath,
                                            password)) {
      m_geoLookupQueue.clear();
      m_geoCancel.reset();
      m_statusLabel->setText(tr("Lookup cancelled."));
      return;
    }
    m_statusLabel->setText(tr("Decrypting geocoding configuration..."));
    const QString path = m_regeocodeConfigPath;
    QtConcurrent::run([path, password]()
                          -> std::expected<QByteArray, EncryptedConfig::Error> {
      QFile file(path);
      if (!file.open(QIODevice::ReadOnly))
        return std::unexpected(EncryptedConfig::Error::InvalidFormat);
      return EncryptedConfig::decrypt(file.readAll(), password);
    }).then(this, [this, password](
                      std::expected<QByteArray, EncryptedConfig::Error> result) {
      if (!result) {
        m_geoLookupQueue.clear();
        m_geoCancel.reset();
        m_statusLabel->setText(tr("Geocoding failed."));
        QMessageBox::warning(this, tr("Geocoding Error"),
                             GeocodingConfigDialog::errorText(result.error()));
        return;
      }
      m_regeocodeIni = *result;
      m_regeocodePassword = password;
      processNextRegeocodeLookup(m_regeocodeIni);
    });
    return;
  }

  QMessageBox msgBox(this);
  msgBox.setWindowTitle(tr("Geocoding configuration missing"));
  msgBox.setText(tr("No encrypted geocoding configuration is loaded.\n\n"
                    "Use the default API (Nominatim) or set up the "
                    "configuration under Settings > Geocoding?"));
  QPushButton *defaultApiBtn =
      msgBox.addButton(tr("Default API (Nominatim)"), QMessageBox::AcceptRole);
  QPushButton *configBtn =
      msgBox.addButton(tr("Geocoding..."), QMessageBox::ActionRole);
  msgBox.addButton(QMessageBox::Cancel);
  msgBox.exec();
  if (msgBox.clickedButton() == defaultApiBtn) {
    QFile defaultConfig(":/resources/data/default-geocoding.ini");
    if (defaultConfig.open(QIODevice::ReadOnly)) {
      processNextRegeocodeLookup(defaultConfig.readAll());
      return;
    }
  }
  m_geoLookupQueue.clear();
  m_geoCancel.reset();
  if (msgBox.clickedButton() == configBtn)
    showGeocodingConfigDialog();
}

void MainWindow::showGeocodingConfigDialog() {
  GeocodingConfigDialog dialog(m_regeocodeIni, m_regeocodeConfigPath,
                               m_regeocodePassword, this);
  connect(&dialog, &GeocodingConfigDialog::configurationLoaded, this,
          [this](const QByteArray &content, const QString &path,
                 const QString &password) {
            m_regeocodeIni = content;
            m_regeocodeConfigPath = path;
            m_regeocodePassword = password;
            m_settings->setValue("Regeocode/configPath", path);
          });
  dialog.exec();
}

// --- Regeocode Batch-Lookup ---
void MainWindow::processNextRegeocodeLookup(const QByteArray &iniContent) {
  if (m_geoLookupQueue.isEmpty()) {
    m_statusLabel->setText(tr("Lookup finished."));
    m_geoCancel.reset();
    QMessageBox::information(this, tr("Finished"),
                             tr("Address lookup completed."));
    m_galleryModel->select();
    return;
  }

  QList<QString> batchFiles;
  while (!m_geoLookupQueue.isEmpty()) {
    batchFiles.append(m_geoLookupQueue.dequeue());
  }

  const std::string ini_content = iniContent.toStdString();

  // Cancellation (AC-3..AC-5): the worker owns a copy of the flag and only
  // accesses this window through a QPointer. startGeoNamesLookup() already
  // claims the flag; reuse it in that case.
  if (!m_geoCancel)
    m_geoCancel = std::make_shared<std::atomic<bool>>(false);
  const regeocode::CancelFlag cancelFlag = m_geoCancel;

  // folder-watch-and-metadata-backup AC-7: the backup is created on the GUI
  // thread after the lookup slot is claimed. A failure resets the cancel flag
  // like every other early exit.
  const auto backupOpt = createBackup(MetadataBackup::Operation::AddressLookup);
  if (!backupOpt) {
    m_geoCancel.reset();
    m_statusLabel->setText(tr("Lookup cancelled."));
    return;
  }
  MetadataBackup backup = *backupOpt;

  // Progress dialog with a Cancel button (AC-4); remove a stale one.
  if (m_geoProgressDlg) {
    m_geoProgressDlg->reset();
    delete m_geoProgressDlg.data();
  }
  m_geoProgressDlg = new QProgressDialog(tr("Geocoding..."), tr("Cancel"), 0,
                                         batchFiles.size(), this);
  m_geoProgressDlg->setWindowModality(Qt::WindowModal);
  m_geoProgressDlg->setMinimumDuration(0);
  m_geoProgressDlg->setValue(0);
  connect(m_geoProgressDlg, &QProgressDialog::canceled, this, [this]() {
    if (m_geoCancel)
      m_geoCancel->store(true, std::memory_order_relaxed);
  });

  QPointer<MainWindow> safeThis(this);
  (void)QtConcurrent::run([safeThis, cancelFlag,
                           batchFiles = std::move(batchFiles), ini_content,
                           backup]() mutable {
    bool cancelled = false;
    const int total = batchFiles.size();
    int processed = 0;
    int backupFailed = 0;
    QStringList backupFailedFiles;
    try {
      auto adapters = regeocode::create_adapters();

      auto config_result = regeocode::ConfigLoader::parse(ini_content);

      // Quota file location (AC-1, AC-2): resolve empty and relative paths
      // against the application data directory; absolute paths stay as they
      // are. Create the directory before the geocoder is built.
      const std::filesystem::path base_dir{
          QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
              .toStdU16String()};
      const std::filesystem::path quota_path =
          regeocode::resolve_quota_path(config_result.quota_file_path,
                                        base_dir);
      QDir().mkpath(QString::fromStdU16String(
          quota_path.parent_path().u16string()));

      auto client = std::make_unique<regeocode::HttpClient>();
      regeocode::ReverseGeocoder geocoder(
          config_result.apis, std::move(adapters), std::move(client),
          quota_path);
      geocoder.set_cancel_flag(cancelFlag);
      geocoder.set_language_resolver([](const std::string &countryCode) {
        return GeoMetadata::localLanguage(QString::fromStdString(countryCode))
            .toStdString();
      });

      std::vector<std::string> priority_list;
      ini::IniFile ini;
      ini.decode(ini_content);
      auto it = ini.find("strategies");
      if (it != ini.end()) {
        auto &section = it->second;
        auto sit = section.find("default");
        if (sit != section.end()) {
          std::string strategy_raw = sit->second.as<std::string>();
          std::stringstream ss(strategy_raw);
          std::string segment;
          while (std::getline(ss, segment, ',')) {
            size_t first = segment.find_first_not_of(' ');
            if (first != std::string::npos) {
              size_t last = segment.find_last_not_of(' ');
              priority_list.push_back(
                  segment.substr(first, (last - first + 1)));
            }
          }
        }
      }
      if (priority_list.empty()) {
        priority_list.push_back("nominatim");
      }

      for (const QString &path : batchFiles) {
        // Stop before the next file once cancellation was requested.
        if (cancelFlag->load(std::memory_order_relaxed)) {
          cancelled = true;
          break;
        }
        Photo p(path);
        QPointF gps = p.getGpsLatLon();
        if (qAbs(gps.x()) < 0.0001 && qAbs(gps.y()) < 0.0001) {
          qWarning() << "Skipping file without GPS:" << path;
        } else {
          try {
            regeocode::Coordinates coords{gps.x(), gps.y()};
            nlohmann::json result =
                geocoder.reverse_geocode_fallback(coords, priority_list, "");

            QString timezone;
            try {
              nlohmann::json tz_result =
                  geocoder.reverse_geocode_json(coords, "timezone");
              if (tz_result.contains("meta") && tz_result.contains("result") &&
                  tz_result["result"].contains("data")) {
                auto resObjTz = tz_result["result"]["data"];
                timezone =
                    QString::fromStdString(resObjTz.value("timezone_id", ""));
              }
            } catch (const regeocode::CancelledError &) {
              throw; // Cancellation must not be swallowed here.
            } catch (const std::exception &) {
              // Optional timezone API might not be configured or exceeded quota
            }

            if (result.contains("meta") && result.contains("result")) {
              const QJsonObject resObj =
                  QJsonDocument::fromJson(
                      QByteArray::fromStdString(result["result"].dump()))
                      .object();
              // folder-watch-and-metadata-backup AC-7: back up the file right
              // before its metadata is changed. On failure it stays unchanged
              // and is counted as failed.
              if (!backup.backupMetadata(path)) {
                ++backupFailed;
                backupFailedFiles.append(path);
              } else if (p.writeAllMetadata(GeoMetadata::build(resObj, timezone),
                                            GeoMetadata::managedKeys())) {
                qDebug() << "Regeocode Data written to:"
                         << QFileInfo(path).fileName();
              }
            }
          } catch (const regeocode::CancelledError &) {
            // lookup-robustness AC-3/AC-4: cancellation ends the batch; it is
            // not reported as an error and no further file is processed. The
            // interrupted file does not count as processed.
            cancelled = true;
            break;
          } catch (const std::exception &e) {
            qWarning() << "Regeocode error for" << path << ":" << e.what();
          }
        }

        // Count a file only once it is finished: written, skipped for missing
        // GPS, or failed with a non-cancel error.
        ++processed;
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [safeThis, processed, total]() {
              if (!safeThis)
                return;
              safeThis->m_statusLabel->setText(safeThis->tr(
                  "Geocoding %1 / %2...").arg(processed).arg(total));
              if (safeThis->m_geoProgressDlg)
                safeThis->m_geoProgressDlg->setValue(processed);
            },
            Qt::QueuedConnection);
      }

      if (!cancelled) {
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [safeThis, backupFailed]() {
              if (!safeThis)
                return;
              safeThis->m_statusLabel->setText(
                  safeThis->tr("Lookup finished."));
              if (safeThis->m_geoProgressDlg)
                safeThis->m_geoProgressDlg->reset();
              QString message = safeThis->tr("Address lookup completed.");
              if (backupFailed > 0) {
                message += "\n" + safeThis->tr("Skipped (backup failed): %1")
                                       .arg(backupFailed);
              }
              QMessageBox::information(safeThis, safeThis->tr("Finished"),
                                       message);
              safeThis->m_galleryModel->select();
              safeThis->m_geoCancel.reset();
            },
            Qt::QueuedConnection);
      }
    } catch (const regeocode::CancelledError &) {
      cancelled = true;
    } catch (const std::exception &e) {
      const QString errMsg = QString::fromStdString(e.what());
      qWarning() << "Regeocode-Fehler:" << errMsg;
      QMetaObject::invokeMethod(
          QCoreApplication::instance(),
          [safeThis, errMsg]() {
            if (!safeThis)
              return;
            safeThis->m_statusLabel->setText(safeThis->tr("Geocoding failed."));
            if (safeThis->m_geoProgressDlg)
              safeThis->m_geoProgressDlg->reset();
            safeThis->m_geoCancel.reset();
            QMessageBox::warning(safeThis, safeThis->tr("Geocoding Error"),
                                 errMsg);
          },
          Qt::QueuedConnection);
    }
    if (cancelled) {
      QMetaObject::invokeMethod(
          QCoreApplication::instance(),
          [safeThis, processed, total, backupFailedFiles]() {
            if (!safeThis)
              return;
            QString message =
                safeThis->tr("Lookup cancelled (%1 of %2 images processed).")
                    .arg(processed)
                    .arg(total);
            // folder-watch-and-metadata-backup AC-7: a cancelled lookup names
            // the files whose backup failed.
            if (!backupFailedFiles.isEmpty()) {
              message += "\n" +
                         safeThis->tr("Skipped (backup failed): %1")
                             .arg(backupFailedFiles.join(", "));
            }
            safeThis->m_statusLabel->setText(message);
            if (safeThis->m_geoProgressDlg)
              safeThis->m_geoProgressDlg->reset();
            safeThis->m_galleryModel->select();
            safeThis->m_geoCancel.reset();
          },
          Qt::QueuedConnection);
    }
  });
}

void MainWindow::showContextMenu(const QPoint &pos) {
  QModelIndex index = m_galleryView->indexAt(pos);
  if (!index.isValid())
    return;
  QMenu contextMenu(this);
  QAction *openAct = contextMenu.addAction(tr("Open"));
  connect(openAct, &QAction::triggered, this,
          [this, index]() { onGalleryDoubleClicked(index); });
  contextMenu.addSeparator();
  if (m_galleryView->selectionModel()->hasSelection()) {
    QAction *webpAct = contextMenu.addAction(tr("Export to WebP..."));
    connect(webpAct, &QAction::triggered, this,
            &MainWindow::exportSelectedToWebP);
    QAction *avifAct = contextMenu.addAction(tr("Export to AVIF..."));
    connect(avifAct, &QAction::triggered, this,
            &MainWindow::exportSelectedToAvif);
    QAction *renameAct = contextMenu.addAction(tr("Rename to Timestamp"));
    connect(renameAct, &QAction::triggered, this,
            &MainWindow::renameSelectedImages);
    contextMenu.addSeparator();
    QAction *setDefCp = contextMenu.addAction(tr("Set Copyright as Default"));
    connect(setDefCp, &QAction::triggered, this,
            &MainWindow::setCopyrightAsDefaultFromCurrent);
    QAction *setDefGps = contextMenu.addAction(tr("Set GPS Data as Default"));
    connect(setDefGps, &QAction::triggered, this,
            &MainWindow::setGpsAsDefaultFromCurrent);
    QAction *setDefAll =
        contextMenu.addAction(tr("Set ALL Metadata as Default"));
    connect(setDefAll, &QAction::triggered, this,
            &MainWindow::setAllAsDefaultFromCurrent);
    contextMenu.addSeparator();
    QAction *gpsAct = contextMenu.addAction(tr("Copy GPS to Clipboard"));
    connect(gpsAct, &QAction::triggered, this, [this, index]() {
      Photo p(m_galleryModel->index(index.row(), 1).data().toString());
      QString gps = p.getGpsString();
      if (!gps.isEmpty()) {
        QGuiApplication::clipboard()->setText(gps);
        m_statusLabel->setText(tr("GPS copied: ") + gps);
      } else
        m_statusLabel->setText(tr("No GPS data found."));
    });
    QAction *pathAct = contextMenu.addAction(tr("Copy Path to Clipboard"));
    connect(pathAct, &QAction::triggered, this, [this, index]() {
      QString path = m_galleryModel->index(index.row(), 1).data().toString();
      QGuiApplication::clipboard()->setText(path);
      m_statusLabel->setText(tr("Path copied."));
    });
  }
  contextMenu.exec(m_galleryView->viewport()->mapToGlobal(pos));
}

void MainWindow::exportSelectedToWebP() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty()) {
    QMessageBox::information(this, tr("WebP Export"),
                             tr("No images selected."));
    return;
  }
  bool optOversize = actWebpOversize->isChecked();
  bool optOverwrite = actWebpOverwrite->isChecked();
  bool optWatermark = actWebpWatermark->isChecked();
  bool optRename = actWebpRename->isChecked();
  m_statusLabel->setText(
      tr("Exporting %1 images to WebP...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);
  QFuture<void> future = QtConcurrent::run(
      [files, safeThis, optOversize, optOverwrite, optWatermark, optRename]() {
        int successCount = 0;
        QStringList skipped;
        for (const QString &path : files) {
          // image-formats-heic export lock: without a decoder (e.g. HEIC
          // without the HEIF plugin), report the file and skip it.
          if (!ImageFormats::canDecode(path)) {
            skipped.append(path);
            continue;
          }
          Photo photo(path);
          photo.setOversizeSmallerPicture(optOversize);
          photo.setOverwriteExistingWebp(optOverwrite);
          photo.setWatermarkWebp(optWatermark);
          photo.setRenameToTimestamp(optRename);
          if (photo.convertImages(75))
            successCount++;
        }
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [safeThis, successCount, skipped, total = files.size()]() {
              if (!safeThis)
                return;
              safeThis->m_statusLabel->setText(
                  safeThis->tr("Export finished: %1 / %2 successful.")
                      .arg(successCount)
                      .arg(total));
              QString message =
                  safeThis->tr("Successfully exported %1 of %2 images.")
                      .arg(successCount)
                      .arg(total);
              if (!skipped.isEmpty())
                message += "\n\n" + safeThis->tr("HEIF plugin missing") + ":\n" +
                           skipped.join('\n');
              QMessageBox::information(safeThis, safeThis->tr("WebP Export"),
                                       message);
            },
            Qt::QueuedConnection);
      });
}

void MainWindow::exportSelectedToAvif() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty()) {
    QMessageBox::information(this, tr("AVIF Export"),
                             tr("No images selected."));
    return;
  }
  bool optOversize = actAvifOversize->isChecked();
  bool optOverwrite = actAvifOverwrite->isChecked();
  bool optWatermark = actAvifWatermark->isChecked();
  bool optRename = actAvifRename->isChecked();
  m_statusLabel->setText(
      tr("Exporting %1 images to AVIF...").arg(files.size()));
  QPointer<MainWindow> safeThis(this);
  (void)QtConcurrent::run(
      [files, safeThis, optOversize, optOverwrite, optWatermark, optRename]() {
        int successCount = 0;
        QStringList skipped;
        for (const QString &path : files) {
          // image-formats-heic export lock: without a decoder (e.g. HEIC
          // without the HEIF plugin), report the file and skip it.
          if (!ImageFormats::canDecode(path)) {
            skipped.append(path);
            continue;
          }
          Photo photo(path);
          photo.setOversizeSmallerPicture(optOversize);
          photo.setOverwriteExistingWebp(optOverwrite);
          photo.setWatermarkWebp(optWatermark);
          photo.setRenameToTimestamp(optRename);
          if (photo.convertImagesAvif(75))
            successCount++;
        }
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [safeThis, successCount, skipped, total = files.size()]() {
              if (!safeThis)
                return;
              safeThis->m_statusLabel->setText(
                  safeThis->tr("Export finished: %1 / %2 successful.")
                      .arg(successCount)
                      .arg(total));
              QString message =
                  safeThis->tr("Successfully exported %1 of %2 images.")
                      .arg(successCount)
                      .arg(total);
              if (!skipped.isEmpty())
                message += "\n\n" + safeThis->tr("HEIF plugin missing") +
                           ":\n" + skipped.join('\n');
              QMessageBox::information(safeThis, safeThis->tr("AVIF Export"),
                                       message);
            },
            Qt::QueuedConnection);
      });
}

QList<QString> MainWindow::getSelectedFilePaths() {
  QList<QString> paths;
  QModelIndexList selected = m_galleryView->selectionModel()->selectedIndexes();
  QSet<int> processedRows;
  for (const QModelIndex &index : selected) {
    if (!processedRows.contains(index.row())) {
      processedRows.insert(index.row());
      QString path = m_galleryModel->index(index.row(), 1).data().toString();
      if (!path.isEmpty())
        paths.append(path);
    }
  }
  return paths;
}

void MainWindow::showDefaultMetaWidget() {
  DefaultMetaWidget *widget = new DefaultMetaWidget();
  widget->setAttribute(Qt::WA_DeleteOnClose);
  widget->setDefaultMeta(&defaultMeta);
  widget->show();
}

void MainWindow::showAboutDialog() {
  QString info =
      QString(
          "<h3>%1 "
          "%2</h3><p>%3</p><hr><table><tr><td><b>Author:</b></td><td>%4</td></"
          "tr><tr><td><b>Organization:</b></td><td>%5</td></"
          "tr><tr><td><b>Created:</b></td><td>%6</td></tr><tr><td><b>Website:</"
          "b></td><td><a href='%7'>%7</a></td></tr></table><hr><small>Built "
          "with Qt %8 | %9 | %10</small>")
          .arg(QString::fromStdString(PROG_LONGNAME))
          .arg(QString::fromStdString(PROJECT_VERSION))
          .arg(QString::fromStdString(PROJECT_DESCRIPTION))
          .arg(QString::fromStdString(PROG_AUTHOR))
          .arg(QString::fromStdString(PROG_ORGANIZATION_NAME))
          .arg(QString::fromStdString(PROG_CREATED))
          .arg(QString::fromStdString(PROJECT_HOMEPAGE_URL))
          .arg(QString::fromStdString(CMAKE_QT_VERSION))
          .arg(QString::fromStdString(CMAKE_CXX_COMPILER))
          .arg(QString::fromStdString(CMAKE_CXX_STANDARD));
  QMessageBox::about(
      this, tr("About") + " " + QString::fromStdString(PROG_LONGNAME), info);
}

// TODO: Upload-Funktion überarbeiten, damit sie den neuen LoginDialog nutzt und
// die Upload-Logik entsprechend anpasst (inkl. Fortschrittsanzeige,
// Fehlerbehandlung, etc.)
void MainWindow::uploadSelectedImages() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty()) {
    QMessageBox::information(this, tr("Upload"), tr("No images selected."));
    return;
  }

  QString url = m_settings->value("Server/uploadUrl").toString();
  if (url.trimmed().isEmpty()) {
    bool ok = false;
    url = QInputDialog::getText(
        this, tr("Set upload URL"), tr("Enter the server upload URL:"),
        QLineEdit::Normal, "http://localhost:8080", &ok);
    if (!ok || url.trimmed().isEmpty()) {
      QMessageBox::warning(this, tr("Upload"),
                           tr("No upload URL set. Upload canceled."));
      return;
    }
    m_settings->setValue("Server/uploadUrl", url.trimmed());
  }
  QUrl parsedUrl(url.trimmed());
  QString host = parsedUrl.host().toLower();
  if (parsedUrl.scheme().toLower() == "http" && host != "localhost" &&
      host != "127.0.0.1" && host != "::1") {
    auto reply = QMessageBox::warning(
        this, tr("Insecure Connection"),
        tr("The configured server URL uses unencrypted HTTP (%1).\n"
           "Credentials and tokens will be transmitted in plaintext.\n\n"
           "Do you really want to continue?")
            .arg(url.trimmed()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply != QMessageBox::Yes) {
      return;
    }
  }
  m_uploader->setServerUrl(url.trimmed());

  LoginDialog loginDlg(this);
  if (loginDlg.exec() != QDialog::Accepted)
    return;

  // --- CRASH FIX: Alten Dialog sicher löschen ---
  if (m_uploadProgressDlg) {
    delete m_uploadProgressDlg;
    m_uploadProgressDlg = nullptr;
  }

  m_uploadProgressDlg = new QProgressDialog(tr("Logging in..."), tr("Cancel"),
                                            0, files.size(), this);
  m_uploadProgressDlg->setWindowModality(Qt::WindowModal);
  m_uploadProgressDlg->setMinimumDuration(0);
  m_uploadProgressDlg->setValue(0);

  m_uploader->disconnect(); // Alte Connections löschen

  // NEU: Pfad aus Dialog holen
  QString targetPath = loginDlg.getPath();

  // Signale verbinden
  connect(m_uploader, &UploadManager::loginSuccessful, this,
          [this, files, targetPath]() {
            m_uploadProgressDlg->setLabelText(tr("Starting upload..."));

            // KORREKTUR: Pfad übergeben
            m_uploader->uploadFiles(files, targetPath);
          });

  connect(m_uploader, &UploadManager::loginFailed, this,
          [this](const QString &msg) {
            m_uploadProgressDlg->reset();
            QMessageBox::warning(this, tr("Login Failed"), msg);
          });

  connect(m_uploader, &UploadManager::uploadProgress, this,
          [this](int current, int total, int percent) {
            m_uploadProgressDlg->setLabelText(
                tr("Uploading image %1 of %2 (%3%)")
                    .arg(current)
                    .arg(total)
                    .arg(percent));
            m_uploadProgressDlg->setValue(current - 1);
          });

  // Cancel aborts the running request (login or upload) and stops the queue.
  connect(m_uploadProgressDlg, &QProgressDialog::canceled, m_uploader,
          &UploadManager::cancel);
  connect(m_uploader, &UploadManager::cancelled, this, [this]() {
    m_uploadProgressDlg->reset();
    m_statusLabel->setText(tr("Upload cancelled."));
  });

  connect(m_uploader, &UploadManager::allFinished, this, [this, files]() {
    m_uploadProgressDlg->setValue(files.size());
    m_uploadProgressDlg->reset();
    QMessageBox::information(this, tr("Upload"),
                             tr("Upload completed successfully."));
  });

  m_uploadProgressDlg->show();

  // Login starten
  m_uploader->login(loginDlg.getUser(), loginDlg.getPass());
}

void MainWindow::showMapForSelection() {
  QList<QString> files = getSelectedFilePaths();
  if (files.isEmpty()) {
    QMessageBox::information(this, tr("Map View"), tr("No images selected."));
    return;
  }

  // Fenster erstellen (Delete on close, damit Speicher frei wird)
  MapWindow *mapWin =
      new MapWindow(this); // 'this' als Parent macht es zum Unterfenster
  mapWin->setAttribute(Qt::WA_DeleteOnClose);
  mapWin->show();

  // Bilder laden
  mapWin->showImages(files);

  // Hinweis, wenn keine GPS Daten gefunden wurden
  // (Kann man optional machen, indem MapWindow einen Rückgabewert liefert)
}
