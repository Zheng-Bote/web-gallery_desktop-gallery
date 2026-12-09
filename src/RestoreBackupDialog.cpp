/**
 * SPDX-FileComment: Implementation of the backup restore dialog
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file RestoreBackupDialog.cpp
 * @brief Implementation of the backup restore dialog.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "RestoreBackupDialog.hpp"

#include "MetadataBackup.hpp"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

RestoreBackupDialog::RestoreBackupDialog(const QString &backupRoot,
                                         QWidget *parent)
    : QDialog(parent) {
  setWindowTitle(tr("Restore Backup"));
  setMinimumSize(560, 320);

  auto *layout = new QVBoxLayout(this);
  m_table = new QTableWidget(this);
  m_table->setColumnCount(3);
  m_table->setHorizontalHeaderLabels(
      {tr("Time"), tr("Operation"), tr("Files")});
  m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
  m_table->setSelectionMode(QAbstractItemView::SingleSelection);
  m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_table->verticalHeader()->setVisible(false);
  m_table->setColumnWidth(0, 180);
  m_table->setColumnWidth(1, 200);
  m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
  layout->addWidget(m_table);

  auto operationLabel = [this](MetadataBackup::Operation op) -> QString {
    switch (op) {
    case MetadataBackup::Operation::AddressLookup:
      return tr("Address lookup");
    case MetadataBackup::Operation::DefaultCopyright:
      return tr("Default copyright");
    case MetadataBackup::Operation::DefaultGps:
      return tr("Default GPS");
    case MetadataBackup::Operation::DefaultAll:
      return tr("Default all");
    case MetadataBackup::Operation::Rename:
      return tr("Rename");
    }
    return QString();
  };

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(backupRoot);
  m_table->setRowCount(backups.size());
  for (int row = 0; row < backups.size(); ++row) {
    const MetadataBackup::Info &info = backups.at(row);
    auto *timeItem = new QTableWidgetItem(
        info.time.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    timeItem->setData(Qt::UserRole, info.dir);
    m_table->setItem(row, 0, timeItem);
    m_table->setItem(row, 1,
                     new QTableWidgetItem(operationLabel(info.op)));
    auto *filesItem = new QTableWidgetItem(QString::number(info.files));
    filesItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_table->setItem(row, 2, filesItem);
  }

  auto *buttons = new QDialogButtonBox(this);
  m_restoreButton =
      buttons->addButton(tr("Restore"), QDialogButtonBox::AcceptRole);
  QPushButton *closeButton =
      buttons->addButton(tr("Close"), QDialogButtonBox::RejectRole);
  layout->addWidget(buttons);

  m_restoreButton->setEnabled(m_table->rowCount() > 0);
  connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
    m_restoreButton->setEnabled(m_table->currentRow() >= 0);
  });
  connect(m_restoreButton, &QPushButton::clicked, this,
          &RestoreBackupDialog::restoreSelected);
  connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);

  if (m_table->rowCount() > 0)
    m_table->selectRow(0);
}

void RestoreBackupDialog::restoreSelected() {
  const int row = m_table->currentRow();
  if (row < 0)
    return;
  const QTableWidgetItem *item = m_table->item(row, 0);
  if (!item)
    return;

  const QString dir = item->data(Qt::UserRole).toString();
  if (QMessageBox::question(
          this, tr("Restore Backup"),
          tr("Restore the selected backup? The metadata of the affected "
             "files is replaced."),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::No) != QMessageBox::Yes)
    return;

  m_selectedDir = dir;
  accept();
}
