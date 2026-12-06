/**
 * SPDX-FileComment: Implementation of the geocoding configuration dialog
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GeocodingConfigDialog.cpp
 * @brief Implementation of the geocoding configuration dialog.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "GeocodingConfigDialog.hpp"
#include "regeocode/adapter_registry.hpp"

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent>

#include <inicpp.h>

#include <algorithm>
#include <functional>
#include <stdexcept>

namespace {

enum Column {
  ColName,
  ColAdapter,
  ColProvider,
  ColUri,
  ColApiKey,
  ColLimit,
  ColTimeout,
  ColSlowdown
};

/// Section name of a row loaded from the configuration; empty for new rows.
const char *kSectionName = "sectionName";

/// Provider names offered by the adapter registry for geocoding APIs.
QStringList geocodingProviders() {
  QStringList names;
  for (const std::string &name : regeocode::adapter_names("geocoding"))
    names.append(QString::fromStdString(name));
  return names;
}

/// Normalize a free-text adapter name into an INI section name.
QString normalizedSectionName(const QString &text) {
  const QString decomposed = text.normalized(QString::NormalizationForm_KD);
  QString out;
  for (const QChar c : decomposed) {
    if (c.isMark())
      continue;
    const QChar lower = c.toLower();
    if ((lower >= 'a' && lower <= 'z') || (lower >= '0' && lower <= '9'))
      out.append(lower);
    else if (!out.isEmpty() && !out.endsWith('_'))
      out.append('_');
  }
  while (out.endsWith('_'))
    out.chop(1);
  return out;
}

/// Effective section type as interpreted by regeocode::ConfigLoader.
std::string sectionType(const std::string &name, ini::IniSection &section) {
  if (name == "config")
    return "config";
  return section.count("type") != 0 ? section["type"].as<std::string>()
                                    : std::string("geocoding");
}

QString fieldText(ini::IniSection &section, const char *key) {
  return section.count(key) != 0
             ? QString::fromStdString(section[key].as<std::string>())
             : QString();
}

int fieldInt(ini::IniSection &section, const char *key, int fallback) {
  bool ok = false;
  const int v = fieldText(section, key).toInt(&ok);
  return ok ? v : fallback;
}

/// Ask for a new password with confirmation.
bool askNewPassword(QWidget *parent, QString &password) {
  bool ok = false;
  const QString first = QInputDialog::getText(
      parent, GeocodingConfigDialog::tr("Set Password"),
      GeocodingConfigDialog::tr("Password for the encrypted configuration:"),
      QLineEdit::Password, QString(), &ok);
  if (!ok || first.isEmpty())
    return false;
  const QString second = QInputDialog::getText(
      parent, GeocodingConfigDialog::tr("Set Password"),
      GeocodingConfigDialog::tr("Repeat the password:"), QLineEdit::Password,
      QString(), &ok);
  if (!ok)
    return false;
  if (first != second) {
    QMessageBox::warning(parent, GeocodingConfigDialog::tr("Set Password"),
                         GeocodingConfigDialog::tr("The passwords differ."));
    return false;
  }
  password = first;
  return true;
}

} // namespace

GeocodingConfigDialog::GeocodingConfigDialog(const QByteArray &iniContent,
                                             const QString &filePath,
                                             const QString &password,
                                             QWidget *parent)
    : QDialog(parent), m_filePath(filePath), m_password(password) {
  setWindowTitle(tr("Geocoding"));
  resize(1100, 450);

  m_pathLabel = new QLabel(this);
  m_pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

  m_table = new QTableWidget(0, 8, this);
  m_table->setHorizontalHeaderLabels(
      {tr("Name"), tr("Adapter"), tr("Provider"), tr("URI"), tr("API Key"),
       tr("Daily limit"), tr("Timeout (s)"), tr("Slowdown (s)")});
  m_table->horizontalHeader()->setSectionResizeMode(ColUri,
                                                    QHeaderView::Stretch);
  m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
  m_table->verticalHeader()->setVisible(false);

  auto *addButton = new QPushButton(tr("Add"), this);
  auto *removeButton = new QPushButton(tr("Remove"), this);
  auto *rowButtons = new QHBoxLayout;
  rowButtons->addWidget(addButton);
  rowButtons->addWidget(removeButton);
  rowButtons->addStretch();

  auto *openButton = new QPushButton(tr("Open..."), this);
  auto *importButton = new QPushButton(tr("Import INI..."), this);
  m_saveButton = new QPushButton(tr("Save"), this);
  auto *saveAsButton = new QPushButton(tr("Save As..."), this);
  auto *closeButton = new QPushButton(tr("Close"), this);
  auto *fileButtons = new QHBoxLayout;
  fileButtons->addWidget(openButton);
  fileButtons->addWidget(importButton);
  fileButtons->addStretch();
  fileButtons->addWidget(m_saveButton);
  fileButtons->addWidget(saveAsButton);
  fileButtons->addWidget(closeButton);

  m_statusLabel = new QLabel(this);

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(m_pathLabel);
  layout->addWidget(m_table);
  layout->addLayout(rowButtons);
  layout->addWidget(m_statusLabel);
  layout->addLayout(fileButtons);

  connect(addButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::addRow);
  connect(removeButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::removeSelectedRows);
  connect(openButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::openEncrypted);
  connect(importButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::importPlaintext);
  connect(m_saveButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::save);
  connect(saveAsButton, &QPushButton::clicked, this,
          &GeocodingConfigDialog::saveAs);
  connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);

  setContent(iniContent);
  updatePathLabel();
}

bool GeocodingConfigDialog::askPassword(QWidget *parent,
                                        const QString &filePath,
                                        QString &password) {
  bool ok = false;
  const QString entered = QInputDialog::getText(
      parent, tr("Password"),
      tr("Password for %1:").arg(QDir::toNativeSeparators(filePath)),
      QLineEdit::Password, QString(), &ok);
  if (!ok || entered.isEmpty())
    return false;
  password = entered;
  return true;
}

QString GeocodingConfigDialog::errorText(EncryptedConfig::Error error) {
  switch (error) {
  case EncryptedConfig::Error::InvalidFormat:
    return tr("The file is not an encrypted geocoding configuration.");
  case EncryptedConfig::Error::UnsupportedParameters:
    return tr("The file uses an unsupported format version or parameters.");
  case EncryptedConfig::Error::AuthenticationFailed:
    return tr("Wrong password or the file was modified.");
  case EncryptedConfig::Error::CryptoFailure:
    break;
  }
  return tr("Encryption failed (OpenSSL 3.2 or newer with Argon2id is "
            "required).");
}

void GeocodingConfigDialog::setContent(const QByteArray &iniContent) {
  m_baseIni = iniContent;
  m_table->setRowCount(0);
  ini::IniFile ini;
  try {
    ini.decode(iniContent.toStdString());
  } catch (const std::exception &e) {
    QMessageBox::warning(this, tr("Geocoding"),
                         tr("The configuration could not be parsed:\n%1")
                             .arg(QString::fromStdString(e.what())));
    return;
  }
  for (auto &[name, section] : ini) {
    if (sectionType(name, section) != "geocoding")
      continue;
    // Legacy files have no "Provider"; there "Adapter" named the provider.
    const QString adapter = fieldText(section, "Adapter");
    const QString provider = section.count("Provider") != 0
                                 ? fieldText(section, "Provider")
                                 : adapter;
    appendRow(QString::fromStdString(name), adapter, provider,
              fieldText(section, "URI"), fieldText(section, "API-Key"),
              fieldInt(section, "daily-limit", 0),
              fieldInt(section, "timeout", 10),
              fieldInt(section, "slowdown", 1));
  }
}

void GeocodingConfigDialog::appendRow(const QString &sectionName,
                                      const QString &adapter,
                                      const QString &provider,
                                      const QString &uri, const QString &apiKey,
                                      int dailyLimit, int timeout,
                                      int slowdown) {
  const int row = m_table->rowCount();
  m_table->insertRow(row);

  // The section name is generated by the system and never edited.
  auto *nameEdit = new QLineEdit(sectionName);
  nameEdit->setReadOnly(true);
  nameEdit->setFrame(false);
  nameEdit->setProperty(kSectionName, sectionName);
  m_table->setCellWidget(row, ColName, nameEdit);

  auto *adapterEdit = new QLineEdit(adapter);
  m_table->setCellWidget(row, ColAdapter, adapterEdit);
  if (sectionName.isEmpty()) {
    nameEdit->setPlaceholderText(tr("(generated)"));
    connect(adapterEdit, &QLineEdit::textChanged, nameEdit,
            [nameEdit](const QString &text) {
              nameEdit->setText(normalizedSectionName(text));
            });
  }

  auto *providerBox = new QComboBox;
  providerBox->addItems(geocodingProviders());
  if (!provider.isEmpty() && providerBox->findText(provider) < 0) {
    // Keep an unsupported provider visible; saving rejects it.
    providerBox->addItem(tr("%1 (unsupported)").arg(provider), provider);
    providerBox->setCurrentIndex(providerBox->count() - 1);
  } else if (!provider.isEmpty()) {
    providerBox->setCurrentText(provider);
  }
  m_table->setCellWidget(row, ColProvider, providerBox);

  m_table->setCellWidget(row, ColUri, new QLineEdit(uri));

  auto *keyEdit = new QLineEdit(apiKey);
  keyEdit->setEchoMode(QLineEdit::PasswordEchoOnEdit);
  m_table->setCellWidget(row, ColApiKey, keyEdit);

  auto *limitBox = new QSpinBox;
  limitBox->setRange(0, 1'000'000);
  limitBox->setSpecialValueText(tr("unlimited"));
  limitBox->setValue(dailyLimit);
  m_table->setCellWidget(row, ColLimit, limitBox);

  auto *timeoutBox = new QSpinBox;
  timeoutBox->setRange(1, 600);
  timeoutBox->setValue(timeout);
  m_table->setCellWidget(row, ColTimeout, timeoutBox);

  auto *slowdownBox = new QSpinBox;
  slowdownBox->setRange(0, 3600);
  slowdownBox->setValue(slowdown);
  slowdownBox->setToolTip(tr("Minimum seconds between two requests"));
  m_table->setCellWidget(row, ColSlowdown, slowdownBox);
}

void GeocodingConfigDialog::addRow() {
  appendRow(QString(), QString(), QString(), QString(), QString(), 0, 10, 1);
  m_table->scrollToBottom();
  m_table->cellWidget(m_table->rowCount() - 1, ColAdapter)->setFocus();
}

void GeocodingConfigDialog::removeSelectedRows() {
  QList<int> rows;
  for (const QModelIndex &index : m_table->selectionModel()->selectedRows())
    rows.append(index.row());
  if (rows.isEmpty() && m_table->currentRow() >= 0)
    rows.append(m_table->currentRow());
  std::sort(rows.begin(), rows.end(), std::greater<>());
  for (int row : rows)
    m_table->removeRow(row);
}

bool GeocodingConfigDialog::buildContent(QByteArray &out,
                                         QString &error) const {
  ini::IniFile ini;
  try {
    ini.decode(m_baseIni.toStdString());
  } catch (const std::exception &e) {
    error = QString::fromStdString(e.what());
    return false;
  }

  // Drop the previous geocoding sections; they are rebuilt from the rows.
  QSet<QString> oldNames;
  for (auto it = ini.begin(); it != ini.end();) {
    if (sectionType(it->first, it->second) == "geocoding") {
      oldNames.insert(QString::fromStdString(it->first));
      it = ini.erase(it);
    } else {
      ++it;
    }
  }

  // Names already taken: remaining sections and rows loaded from the file.
  QSet<QString> usedNames;
  for (const auto &entry : ini)
    usedNames.insert(QString::fromStdString(entry.first));
  for (int row = 0; row < m_table->rowCount(); ++row)
    usedNames.insert(
        m_table->cellWidget(row, ColName)->property(kSectionName).toString());
  usedNames.remove(QString());

  const QStringList providers = geocodingProviders();
  QSet<QString> newNames;
  for (int row = 0; row < m_table->rowCount(); ++row) {
    const QString adapter =
        static_cast<QLineEdit *>(m_table->cellWidget(row, ColAdapter))
            ->text()
            .trimmed();
    const auto *providerBox =
        static_cast<QComboBox *>(m_table->cellWidget(row, ColProvider));
    const QString provider = providerBox->currentData().isValid()
                                 ? providerBox->currentData().toString()
                                 : providerBox->currentText();
    const QString uri =
        static_cast<QLineEdit *>(m_table->cellWidget(row, ColUri))
            ->text()
            .trimmed();
    if (adapter.isEmpty()) {
      error = tr("Row %1: the adapter name is missing.").arg(row + 1);
      return false;
    }
    if (!providers.contains(provider)) {
      error = tr("Row %1: the provider \"%2\" is not supported.")
                  .arg(row + 1)
                  .arg(provider);
      return false;
    }
    if (uri.isEmpty()) {
      error = tr("Row %1: the URI is missing.").arg(row + 1);
      return false;
    }

    QString name =
        m_table->cellWidget(row, ColName)->property(kSectionName).toString();
    if (name.isEmpty()) {
      // New row: derive a unique section name from the adapter name.
      QString base = normalizedSectionName(adapter);
      if (base.isEmpty())
        base = provider;
      name = base;
      for (int n = 2; usedNames.contains(name); ++n)
        name = QString("%1_%2").arg(base).arg(n);
      usedNames.insert(name);
    }
    newNames.insert(name);

    ini::IniSection &section = ini[name.toStdString()];
    section["Adapter"] = adapter.toStdString();
    section["Provider"] = provider.toStdString();
    section["URI"] = uri.toStdString();
    section["API-Key"] =
        static_cast<QLineEdit *>(m_table->cellWidget(row, ColApiKey))
            ->text()
            .trimmed()
            .toStdString();
    section["daily-limit"] =
        static_cast<QSpinBox *>(m_table->cellWidget(row, ColLimit))->value();
    section["timeout"] =
        static_cast<QSpinBox *>(m_table->cellWidget(row, ColTimeout))->value();
    section["slowdown"] =
        static_cast<QSpinBox *>(m_table->cellWidget(row, ColSlowdown))->value();
    section["type"] = std::string("geocoding");
  }

  // Drop removed entries from the strategy lists.
  for (auto &[sectionName, section] : ini) {
    if (sectionType(sectionName, section) != "strategies")
      continue;
    for (auto &[key, field] : section) {
      if (key == "type")
        continue;
      QStringList kept;
      for (const QString &raw :
           QString::fromStdString(field.as<std::string>()).split(',')) {
        const QString entry = raw.trimmed();
        if (entry.isEmpty() ||
            (oldNames.contains(entry) && !newNames.contains(entry)))
          continue;
        kept.append(entry);
      }
      field = kept.join(", ").toStdString();
    }
  }

  out = QByteArray::fromStdString(ini.encode());
  return true;
}

void GeocodingConfigDialog::setBusy(bool busy, const QString &message) {
  for (QWidget *w : findChildren<QWidget *>(Qt::FindDirectChildrenOnly)) {
    if (w != m_statusLabel)
      w->setEnabled(!busy);
  }
  m_statusLabel->setText(message);
}

void GeocodingConfigDialog::updatePathLabel() {
  m_pathLabel->setText(
      m_filePath.isEmpty()
          ? tr("File: (not saved)")
          : tr("File: %1").arg(QDir::toNativeSeparators(m_filePath)));
  m_saveButton->setEnabled(!m_filePath.isEmpty() && !m_password.isEmpty());
}

void GeocodingConfigDialog::openEncrypted() {
  const QString filePath = QFileDialog::getOpenFileName(
      this, tr("Open Geocoding Config"), QDir::homePath(), tr("Encrypted Geocoding Config (*.geoenc)"));
  if (filePath.isEmpty())
    return;
  QString password;
  if (!askPassword(this, filePath, password))
    return;

  setBusy(true, tr("Decrypting..."));
  QtConcurrent::run([filePath, password]()
                        -> std::expected<QByteArray, EncryptedConfig::Error> {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
      return std::unexpected(EncryptedConfig::Error::InvalidFormat);
    return EncryptedConfig::decrypt(file.readAll(), password);
  }).then(this, [this, filePath, password](
                    std::expected<QByteArray, EncryptedConfig::Error> result) {
    setBusy(false);
    if (!result) {
      QMessageBox::warning(this, tr("Open Geocoding Config"),
                           errorText(result.error()));
      return;
    }
    m_filePath = filePath;
    m_password = password;
    setContent(*result);
    updatePathLabel();
    emit configurationLoaded(*result, m_filePath, m_password);
  });
}

void GeocodingConfigDialog::importPlaintext() {
  const QString filePath = QFileDialog::getOpenFileName(
      this, tr("Import INI"), QDir::homePath(),
      tr("INI Files (*.ini *.ini_example);;All Files (*)"));
  if (filePath.isEmpty())
    return;
  QFile file(filePath);
  if (!file.open(QIODevice::ReadOnly)) {
    QMessageBox::warning(this, tr("Import INI"), file.errorString());
    return;
  }
  const QByteArray content = file.readAll();
  if (EncryptedConfig::isEncrypted(content)) {
    QMessageBox::warning(this, tr("Import INI"),
                         tr("This file is encrypted. Use \"Open...\" instead."));
    return;
  }
  // The imported content is not bound to an encrypted file yet.
  m_filePath.clear();
  m_password.clear();
  setContent(content);
  updatePathLabel();
  m_statusLabel->setText(
      tr("Imported. Use \"Save As...\" to store the configuration encrypted."));
}

void GeocodingConfigDialog::save() {
  if (m_filePath.isEmpty() || m_password.isEmpty()) {
    saveAs();
    return;
  }
  writeEncrypted(m_filePath, m_password);
}

void GeocodingConfigDialog::saveAs() {
  QString filePath = QFileDialog::getSaveFileName(
      this, tr("Save Geocoding Config"),
      m_filePath.isEmpty() ? QDir::homePath() : m_filePath,
      tr("Encrypted Geocoding Config (*.geoenc)"));
  if (filePath.isEmpty())
    return;
  if (!filePath.endsWith(".geoenc", Qt::CaseInsensitive))
    filePath += ".geoenc";
  QString password;
  if (!askNewPassword(this, password))
    return;
  writeEncrypted(filePath, password);
}

void GeocodingConfigDialog::writeEncrypted(const QString &filePath,
                                           const QString &password) {
  QByteArray content;
  QString error;
  if (!buildContent(content, error)) {
    QMessageBox::warning(this, tr("Save Geocoding Config"), error);
    return;
  }

  setBusy(true, tr("Encrypting..."));
  QtConcurrent::run([content, filePath, password]() -> QString {
    const auto encrypted = EncryptedConfig::encrypt(content, password);
    if (!encrypted)
      return errorText(encrypted.error());
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(*encrypted) != encrypted->size() || !file.commit())
      return file.errorString();
    return QString();
  }).then(this, [this, content, filePath, password](const QString &failure) {
    setBusy(false);
    if (!failure.isEmpty()) {
      QMessageBox::warning(this, tr("Save Geocoding Config"), failure);
      return;
    }
    m_filePath = filePath;
    m_password = password;
    setContent(content);
    updatePathLabel();
    m_statusLabel->setText(tr("Saved."));
    emit configurationLoaded(content, m_filePath, m_password);
  });
}
