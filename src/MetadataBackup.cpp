/**
 * SPDX-FileComment: Implementation of the metadata backup store
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file MetadataBackup.cpp
 * @brief Implementation of the metadata backup store.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "MetadataBackup.hpp"

#include "ImageFormats.hpp"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

#include <exiv2/exiv2.hpp>

#include <algorithm>
#include <utility>

namespace {

QString operationKey(MetadataBackup::Operation op) {
  switch (op) {
  case MetadataBackup::Operation::AddressLookup:
    return QStringLiteral("address-lookup");
  case MetadataBackup::Operation::DefaultCopyright:
    return QStringLiteral("default-copyright");
  case MetadataBackup::Operation::DefaultGps:
    return QStringLiteral("default-gps");
  case MetadataBackup::Operation::DefaultAll:
    return QStringLiteral("default-all");
  case MetadataBackup::Operation::Rename:
    return QStringLiteral("rename");
  }
  return QStringLiteral("default-all");
}

bool parseOperation(const QString &key, MetadataBackup::Operation *op) {
  if (key == QLatin1String("address-lookup"))
    *op = MetadataBackup::Operation::AddressLookup;
  else if (key == QLatin1String("default-copyright"))
    *op = MetadataBackup::Operation::DefaultCopyright;
  else if (key == QLatin1String("default-gps"))
    *op = MetadataBackup::Operation::DefaultGps;
  else if (key == QLatin1String("default-all"))
    *op = MetadataBackup::Operation::DefaultAll;
  else if (key == QLatin1String("rename"))
    *op = MetadataBackup::Operation::Rename;
  else
    return false;
  return true;
}

QString manifestPath(const QString &dir) {
  return QDir(dir).filePath(QStringLiteral("manifest.jsonl"));
}

/**
 * @brief Append one JSON object as a line; the file is opened and closed per
 * entry so a crash leaves a readable manifest.
 */
bool appendJsonLine(const QString &path, const QJsonObject &object,
                    QString *error) {
  QFile file(path);
  if (!file.open(QIODevice::Append | QIODevice::WriteOnly)) {
    *error = file.errorString();
    return false;
  }
  QByteArray line = QJsonDocument(object).toJson(QJsonDocument::Compact);
  line.append('\n');
  if (file.write(line) != line.size()) {
    *error = file.errorString();
    return false;
  }
  return true;
}

/// Count the manifest entries: only lines that are valid JSON objects with a
/// "file" key. A truncated line from a crash and the header are not counted.
int countManifestEntries(const QString &dir) {
  QFile file(manifestPath(dir));
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    return 0;
  int count = 0;
  while (!file.atEnd()) {
    const QByteArray line = file.readLine().trimmed();
    if (line.isEmpty())
      continue;
    const QJsonDocument document = QJsonDocument::fromJson(line);
    if (!document.isObject())
      continue;
    if (!document.object().contains(QStringLiteral("file")))
      continue;
    ++count;
  }
  return count;
}

/// Copy @p source over @p target atomically: write the content through a
/// QSaveFile, which renames a temporary file into place. A half-written sidecar
/// is never left behind.
bool copyAtomic(const QString &source, const QString &target) {
  QFile in(source);
  if (!in.open(QIODevice::ReadOnly))
    return false;
  QSaveFile out(target);
  if (!out.open(QIODevice::WriteOnly))
    return false;
  const QByteArray content = in.readAll();
  if (out.write(content) != content.size()) {
    out.cancelWriting();
    return false;
  }
  return out.commit();
}

/// Parse the time stamp and operation out of a backup directory name.
bool parseBackupName(const QString &name, QString *stamp,
                     MetadataBackup::Operation *op, int *suffix) {
  static const QRegularExpression pattern(
      QStringLiteral("^(\\d{8}-\\d{6})-(address-lookup|default-copyright|"
                     "default-gps|default-all|rename)(?:-(\\d+))?$"));
  const QRegularExpressionMatch match = pattern.match(name);
  if (!match.hasMatch())
    return false;
  *stamp = match.captured(1);
  if (!parseOperation(match.captured(2), op))
    return false;
  *suffix = match.captured(3).isEmpty() ? 1 : match.captured(3).toInt();
  return true;
}

/// Remove everything but the newest @p keep operations. @p keepDir is the
/// directory created just now and is never removed.
void pruneOldBackups(const QString &root, int keep, const QString &keepDir) {
  if (keep < 1)
    keep = 1;
  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  for (int i = keep; i < backups.size(); ++i) {
    if (QDir::cleanPath(backups.at(i).dir) == QDir::cleanPath(keepDir))
      continue;
    QDir(backups.at(i).dir).removeRecursively();
  }
}

} // namespace

std::expected<MetadataBackup, QString>
MetadataBackup::begin(Operation op, const QString &root, int keep) {
  if (root.isEmpty())
    return std::unexpected(QStringLiteral("empty backup root"));
  QDir rootDir(root);
  if (!rootDir.exists() && !rootDir.mkpath(QStringLiteral(".")))
    return std::unexpected(
        QStringLiteral("cannot create backup root %1").arg(root));

  const QDateTime now = QDateTime::currentDateTime();
  const QString stamp = now.toString(QStringLiteral("yyyyMMdd-HHmmss"));
  const QString base = stamp + '-' + operationKey(op);

  // folder-watch-and-metadata-backup AC-10: continue the suffix across all
  // operations of the same second, independent of the operation. Pruning may
  // have deleted lower suffixes, and a reused name would sort older than the
  // remaining -2..-N entries and be pruned again.
  int highestSuffix = 0;
  const QStringList existing = rootDir.entryList(
      QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  for (const QString &entry : existing) {
    QString entryStamp;
    MetadataBackup::Operation entryOp = MetadataBackup::Operation::DefaultAll;
    int suffix = 1;
    if (!parseBackupName(entry, &entryStamp, &entryOp, &suffix))
      continue;
    if (entryStamp == stamp)
      highestSuffix = std::max(highestSuffix, suffix);
  }
  const QString name =
      highestSuffix == 0 ? base
                         : base + '-' + QString::number(highestSuffix + 1);

  const QString dir = rootDir.filePath(name);
  if (!QDir().mkpath(dir))
    return std::unexpected(QStringLiteral("cannot create backup %1").arg(dir));

  QJsonObject header;
  header.insert(QStringLiteral("operation"), operationKey(op));
  header.insert(QStringLiteral("time"), now.toString(Qt::ISODate));
  QString error;
  if (!appendJsonLine(manifestPath(dir), header, &error)) {
    QDir(dir).removeRecursively();
    return std::unexpected(
        QStringLiteral("cannot write manifest in %1: %2").arg(dir, error));
  }

  pruneOldBackups(root, keep, dir);

  MetadataBackup backup;
  backup.m_state = std::make_shared<State>();
  backup.m_state->dir = dir;
  return backup;
}

bool MetadataBackup::backupMetadata(const QString &path) {
  if (!m_state)
    return false;

  // Hold the lock for the whole entry: the counter and the manifest append
  // must stay in step even if several workers share this instance.
  std::lock_guard<std::mutex> lock(m_state->mutex);

  // image-formats-heic AC-8: a missing file fails like any other format; the
  // sidecar branch must not succeed just because an orphan sidecar exists.
  if (!QFile::exists(path)) {
    qWarning() << "[Backup] Missing file for" << path;
    return false;
  }

  const QString number =
      QStringLiteral("%1").arg(m_state->counter + 1, 6, 10, QLatin1Char('0'));

  // image-formats-heic AC-8: for sidecar formats the sidecar itself is backed
  // up, or its absence is recorded. The image file is never copied.
  if (ImageFormats::metadataWrite(path) ==
      ImageFormats::MetadataWrite::Sidecar) {
    const QString sidecar = ImageFormats::sidecarPath(path);
    const QString sidecarName = number + QStringLiteral(".xmp");
    const QString sidecarPath = QDir(m_state->dir).filePath(sidecarName);

    QJsonObject entry;
    entry.insert(QStringLiteral("file"), path);
    if (QFile::exists(sidecar)) {
      QFile::remove(sidecarPath);
      if (!QFile::copy(sidecar, sidecarPath)) {
        qWarning() << "[Backup] Cannot copy the sidecar for" << path;
        return false;
      }
      entry.insert(QStringLiteral("sidecar"), sidecarName);
    } else {
      entry.insert(QStringLiteral("sidecar"), QJsonValue(QJsonValue::Null));
    }

    QString error;
    if (!appendJsonLine(manifestPath(m_state->dir), entry, &error)) {
      qWarning() << "[Backup] Cannot append manifest entry:" << error;
      QFile::remove(sidecarPath);
      return false;
    }

    ++m_state->counter;
    return true;
  }

  const QString exvName = number + QStringLiteral(".exv");
  const QString exvPath = QDir(m_state->dir).filePath(exvName);

  try {
    auto source = Exiv2::ImageFactory::open(path.toStdString());
    source->readMetadata();
    auto exv = Exiv2::ImageFactory::create(Exiv2::ImageType::exv,
                                           exvPath.toStdString());
    exv->setExifData(source->exifData());
    exv->setIptcData(source->iptcData());
    exv->setXmpData(source->xmpData());
    exv->writeMetadata();
  } catch (const Exiv2::Error &e) {
    qWarning() << "[Backup] Exiv2 error for" << path << ":" << e.what();
    QFile::remove(exvPath);
    return false;
  } catch (const std::exception &e) {
    qWarning() << "[Backup] Cannot back up" << path << ":" << e.what();
    QFile::remove(exvPath);
    return false;
  }

  QJsonObject entry;
  entry.insert(QStringLiteral("file"), path);
  entry.insert(QStringLiteral("exv"), exvName);

  QString error;
  if (!appendJsonLine(manifestPath(m_state->dir), entry, &error)) {
    qWarning() << "[Backup] Cannot append manifest entry:" << error;
    QFile::remove(exvPath);
    return false;
  }

  ++m_state->counter;
  return true;
}

bool MetadataBackup::recordRename(const QString &oldPath,
                                  const QString &newPath) {
  if (!m_state)
    return false;

  QJsonObject entry;
  entry.insert(QStringLiteral("file"), newPath);
  entry.insert(QStringLiteral("renamedFrom"), oldPath);

  QString error;
  std::lock_guard<std::mutex> lock(m_state->mutex);
  if (!appendJsonLine(manifestPath(m_state->dir), entry, &error)) {
    qWarning() << "[Backup] Cannot append rename entry:" << error;
    return false;
  }
  return true;
}

QList<MetadataBackup::Info> MetadataBackup::list(const QString &root) {
  struct Sortable {
    Info info;
    QString stamp;
    int suffix;
  };

  QList<Sortable> sortable;
  QDir rootDir(root);
  if (!rootDir.exists())
    return {};

  const QFileInfoList dirs = rootDir.entryInfoList(
      QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
  for (const QFileInfo &entry : dirs) {
    Info info;
    QString stamp;
    int suffix = 1;
    if (!parseBackupName(entry.fileName(), &stamp, &info.op, &suffix))
      continue;
    info.dir = QDir::cleanPath(entry.absoluteFilePath());
    info.time = QDateTime::fromString(stamp,
                                      QStringLiteral("yyyyMMdd-HHmmss"));
    info.files = countManifestEntries(info.dir);
    sortable.append({info, stamp, suffix});
  }

  std::sort(sortable.begin(), sortable.end(),
            [](const Sortable &a, const Sortable &b) {
              if (a.stamp != b.stamp)
                return a.stamp > b.stamp;
              return a.suffix > b.suffix;
            });

  QList<Info> result;
  result.reserve(sortable.size());
  for (const Sortable &entry : sortable)
    result.append(entry.info);
  return result;
}

MetadataBackup::RestoreResult
MetadataBackup::restore(const QString &backupDir) {
  RestoreResult result;
  QFile manifest(manifestPath(backupDir));
  if (!manifest.open(QIODevice::ReadOnly | QIODevice::Text)) {
    // folder-watch-and-metadata-backup AC-9: an unreadable manifest is
    // reported as an error instead of silently restoring nothing.
    result.error =
        QStringLiteral("cannot read manifest %1: %2")
            .arg(manifestPath(backupDir), manifest.errorString());
    return result;
  }

  QList<QJsonObject> entries;
  while (!manifest.atEnd()) {
    const QByteArray line = manifest.readLine().trimmed();
    if (line.isEmpty())
      continue;
    const QJsonDocument document = QJsonDocument::fromJson(line);
    if (document.isObject())
      entries.append(document.object());
  }

  // folder-watch-and-metadata-backup AC-9: entries are processed in reverse
  // order so a later change of the same file is undone first.
  for (int i = entries.size() - 1; i >= 0; --i) {
    const QJsonObject &entry = entries.at(i);
    const QString file = entry.value(QStringLiteral("file")).toString();
    if (file.isEmpty())
      continue;

    if (entry.contains(QStringLiteral("sidecar"))) {
      // image-formats-heic AC-8: restore the sidecar copy, or delete a sidecar
      // that the operation created when there was none before.
      if (!QFile::exists(file)) {
        result.skipped.append(file);
        continue;
      }
      const QJsonValue sidecarValue = entry.value(QStringLiteral("sidecar"));
      const QString target = ImageFormats::sidecarPath(file);
      if (sidecarValue.isNull()) {
        if (QFile::exists(target) && !QFile::remove(target)) {
          qWarning() << "[Backup] Cannot remove the sidecar for" << file;
          result.skipped.append(file);
          continue;
        }
      } else if (sidecarValue.isString() &&
                 !sidecarValue.toString().isEmpty()) {
        const QString source =
            QDir(backupDir).filePath(sidecarValue.toString());
        if (!QFile::exists(source) || !copyAtomic(source, target)) {
          qWarning() << "[Backup] Cannot restore the sidecar for" << file;
          result.skipped.append(file);
          continue;
        }
      } else {
        result.skipped.append(file);
        continue;
      }
      ++result.restored;
      result.changedPaths.append(file);
    } else if (entry.contains(QStringLiteral("exv"))) {
      // image-formats-heic AC-9: the .exv branch only writes formats whose
      // metadata belongs in the file itself.
      if (ImageFormats::metadataWrite(file) !=
          ImageFormats::MetadataWrite::InFile) {
        result.skipped.append(file);
        continue;
      }
      const QString exvPath =
          QDir(backupDir).filePath(entry.value(QStringLiteral("exv")).toString());
      if (!QFile::exists(file) || !QFile::exists(exvPath)) {
        result.skipped.append(file);
        continue;
      }
      try {
        auto backupImage =
            Exiv2::ImageFactory::open(exvPath.toStdString());
        backupImage->readMetadata();
        auto image = Exiv2::ImageFactory::open(file.toStdString());
        image->readMetadata();
        image->setExifData(backupImage->exifData());
        image->setIptcData(backupImage->iptcData());
        image->setXmpData(backupImage->xmpData());
        image->writeMetadata();
      } catch (const Exiv2::Error &e) {
        qWarning() << "[Backup] Restore error for" << file << ":" << e.what();
        result.skipped.append(file);
        continue;
      } catch (const std::exception &e) {
        qWarning() << "[Backup] Cannot restore" << file << ":" << e.what();
        result.skipped.append(file);
        continue;
      }
      ++result.restored;
      result.changedPaths.append(file);
    } else if (entry.contains(QStringLiteral("renamedFrom"))) {
      const QString oldPath =
          entry.value(QStringLiteral("renamedFrom")).toString();
      if (oldPath.isEmpty() || !QFile::exists(file) ||
          QFile::exists(oldPath)) {
        result.skipped.append(file);
        continue;
      }
      if (!QFile::rename(file, oldPath)) {
        result.skipped.append(file);
        continue;
      }
      // image-formats-heic AC-8: renaming back takes the sidecar along.
      const QString newSidecar = ImageFormats::sidecarPath(file);
      const QString oldSidecar = ImageFormats::sidecarPath(oldPath);
      if (QFile::exists(newSidecar) &&
          !QFile::rename(newSidecar, oldSidecar)) {
        qWarning() << "[Backup] Cannot move the sidecar back for" << file;
        QFile::rename(oldPath, file);
        result.skipped.append(file);
        continue;
      }
      ++result.restored;
      result.changedPaths.append(file);
      result.changedPaths.append(oldPath);
    }
  }

  return result;
}
