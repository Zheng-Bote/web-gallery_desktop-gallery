/**
 * SPDX-FileComment: Backup of Exif, IPTC and XMP data before bulk operations
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file MetadataBackup.hpp
 * @brief Backup and restore of metadata before bulk operations.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

#include <expected>
#include <memory>
#include <mutex>

/**
 * @class MetadataBackup
 * @brief Stores the Exif, IPTC and XMP blocks of files before a bulk
 * operation and restores them on request.
 *
 * One instance represents one operation directory. The counters and the
 * manifest writer live behind a shared state with a mutex, so a worker lambda
 * can hold a copy of the instance and write from its own thread.
 */
class MetadataBackup {
public:
  /**
   * @brief The bulk operation that owns a backup.
   */
  enum class Operation {
    AddressLookup,
    DefaultCopyright,
    DefaultGps,
    DefaultAll,
    Rename
  };

  /**
   * @brief Create the directory of a new operation and prune old backups.
   * @param op The operation that is about to change files.
   * @param root The backup root, usually <AppDataLocation>/backups.
   * @param keep The maximum number of operations to keep, including the new.
   * @return The backup instance or an error message.
   */
  static std::expected<MetadataBackup, QString>
  begin(Operation op, const QString &root, int keep = 20);

  /**
   * @brief Thread-safe. Write NNNNNN.exv with the Exif, IPTC and XMP blocks
   * of @p path and append {"file": path, "exv": "NNNNNN.exv"} to the manifest.
   * For formats written to a sidecar (HEIC/HEIF) the sidecar is copied as
   * NNNNNN.xmp and the entry is {"file": path, "sidecar": "NNNNNN.xmp"}, or
   * {"file": path, "sidecar": null} when no sidecar exists.
   * @return false when the backup file or the manifest entry cannot be written.
   */
  bool backupMetadata(const QString &path);

  /**
   * @brief Thread-safe. Append {"file": newPath, "renamedFrom": oldPath}.
   * @return false when the manifest entry cannot be written.
   */
  bool recordRename(const QString &oldPath, const QString &newPath);

  /**
   * @brief A stored operation as shown in the restore dialog.
   */
  struct Info {
    QString dir;
    Operation op;
    QDateTime time;
    int files;
  };

  /**
   * @brief List the stored operations below @p root, newest first.
   */
  static QList<Info> list(const QString &root);

  /**
   * @brief The outcome of restoring one operation.
   */
  struct RestoreResult {
    int restored{0};
    QStringList skipped;
    QStringList changedPaths;
    /// Non-empty when the backup could not be read at all.
    QString error;
  };

  /**
   * @brief Restore one operation in reverse order.
   *
   * Metadata entries set the Exif, IPTC and XMP blocks from the .exv file.
   * Sidecar entries copy the stored sidecar back or delete a sidecar that did
   * not exist before the operation.
   * Rename entries rename newPath back to renamedFrom when newPath exists and
   * renamedFrom does not, taking an existing sidecar along.
   */
  static RestoreResult restore(const QString &backupDir);

private:
  struct State {
    QString dir;
    int counter{0};
    std::mutex mutex;
  };

  std::shared_ptr<State> m_state;
};
