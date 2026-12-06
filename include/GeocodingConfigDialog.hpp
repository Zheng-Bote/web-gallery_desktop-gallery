/**
 * SPDX-FileComment: Dialog for editing the encrypted geocoding configuration
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GeocodingConfigDialog.hpp
 * @brief Dialog for editing the encrypted geocoding configuration.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include "EncryptedConfig.hpp"

#include <QByteArray>
#include <QDialog>
#include <QString>

class QLabel;
class QPushButton;
class QTableWidget;

/**
 * @class GeocodingConfigDialog
 * @brief Edits the `type = geocoding` sections of a regeocode configuration.
 *
 * Each row shows the system-generated, read-only section name, the user's
 * free-text adapter name and the response provider chosen from
 * regeocode::adapter_names().
 *
 * Other sections are kept unchanged. The configuration can be opened from an
 * encrypted file, imported from a plaintext INI and saved encrypted
 * (Argon2id + AES-256-GCM) to a user-chosen path. Cryptographic work runs on
 * a worker thread.
 */
class GeocodingConfigDialog : public QDialog {
  Q_OBJECT
public:
  /**
   * @brief Constructor.
   * @param iniContent Decrypted configuration of the session (may be empty).
   * @param filePath Path of the encrypted file of the session (may be empty).
   * @param password Password of the session configuration (may be empty).
   * @param parent Parent widget.
   */
  GeocodingConfigDialog(const QByteArray &iniContent, const QString &filePath,
                        const QString &password, QWidget *parent = nullptr);

  /**
   * @brief Ask the user for the password of an encrypted file.
   * @param parent Parent widget.
   * @param filePath File the password is asked for.
   * @param[out] password The entered password.
   * @return true if the user entered a non-empty password.
   */
  static bool askPassword(QWidget *parent, const QString &filePath,
                          QString &password);

  /**
   * @brief Translate an encryption error into a user-facing message.
   * @param error The error.
   * @return The translated message.
   */
  static QString errorText(EncryptedConfig::Error error);

signals:
  /**
   * @brief Emitted after an encrypted configuration was opened or saved.
   * @param iniContent The decrypted configuration.
   * @param filePath Path of the encrypted file.
   * @param password The password of the file.
   */
  void configurationLoaded(const QByteArray &iniContent,
                           const QString &filePath, const QString &password);

private slots:
  void addRow();
  void removeSelectedRows();
  void openEncrypted();
  void importPlaintext();
  void save();
  void saveAs();

private:
  void setContent(const QByteArray &iniContent);
  void appendRow(const QString &sectionName, const QString &adapter,
                 const QString &provider, const QString &uri,
                 const QString &apiKey, int dailyLimit, int timeout,
                 int slowdown);
  bool buildContent(QByteArray &out, QString &error) const;
  void writeEncrypted(const QString &filePath, const QString &password);
  void setBusy(bool busy, const QString &message = QString());
  void updatePathLabel();

  QByteArray m_baseIni; ///< Full configuration incl. non-geocoding sections.
  QString m_filePath;   ///< Encrypted file of the current content.
  QString m_password;   ///< Password of m_filePath.

  QLabel *m_pathLabel;
  QLabel *m_statusLabel;
  QTableWidget *m_table;
  QPushButton *m_saveButton;
};
