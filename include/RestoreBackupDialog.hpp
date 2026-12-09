/**
 * SPDX-FileComment: Dialog that lists stored metadata backups
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file RestoreBackupDialog.hpp
 * @brief Dialog that lists stored metadata backups for restoring.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QDialog>
#include <QString>

class QPushButton;
class QTableWidget;

/**
 * @class RestoreBackupDialog
 * @brief Presentation of the stored operations; the restore itself runs in
 * MainWindow.
 */
class RestoreBackupDialog : public QDialog {
  Q_OBJECT

public:
  /**
   * @brief Fill the table from MetadataBackup::list().
   * @param backupRoot The backup root directory.
   * @param parent The parent widget.
   */
  explicit RestoreBackupDialog(const QString &backupRoot,
                               QWidget *parent = nullptr);

  /**
   * @brief The directory selected and confirmed by the user.
   */
  QString selectedBackupDir() const { return m_selectedDir; }

private slots:
  void restoreSelected();

private:
  QString m_selectedDir;
  QTableWidget *m_table{nullptr};
  QPushButton *m_restoreButton{nullptr};
};
