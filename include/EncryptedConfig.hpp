/**
 * SPDX-FileComment: Password-based encryption of configuration files
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file EncryptedConfig.hpp
 * @brief Password-based encryption of configuration files.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QByteArray>
#include <QString>
#include <expected>

/**
 * @namespace EncryptedConfig
 * @brief Encrypts and decrypts configuration content with a password.
 *
 * The key is derived with Argon2id, the content is encrypted with
 * AES-256-GCM. File layout (version 1, integers big-endian):
 *
 * | Offset | Size | Field                      |
 * |--------|------|----------------------------|
 * | 0      | 4    | magic `DGGC`               |
 * | 4      | 1    | format version (`1`)       |
 * | 5      | 4    | Argon2id memory cost (KiB) |
 * | 9      | 4    | Argon2id iterations        |
 * | 13     | 4    | Argon2id lanes             |
 * | 17     | 16   | salt                       |
 * | 33     | 12   | GCM nonce                  |
 * | 45     | n    | ciphertext                 |
 * | 45 + n | 16   | GCM tag                    |
 *
 * The first 45 bytes are authenticated as additional data. All functions
 * are blocking (Argon2id is deliberately slow) and thread-safe; call them
 * from a worker thread.
 */
namespace EncryptedConfig {

/**
 * @brief Failure reasons of encryption and decryption.
 */
enum class Error {
  InvalidFormat,         ///< Not an encrypted configuration file.
  UnsupportedParameters, ///< Unknown version or out-of-range KDF parameters.
  AuthenticationFailed,  ///< Wrong password or modified file.
  CryptoFailure          ///< OpenSSL error (e.g. Argon2id not available).
};

/**
 * @brief Check whether the data starts with the encrypted file magic.
 * @param data File content.
 * @return true if the data looks like an encrypted configuration.
 */
bool isEncrypted(const QByteArray &data);

/**
 * @brief Encrypt plaintext with a password.
 * @param plaintext Content to encrypt.
 * @param password Password; must not be empty.
 * @return The encrypted file content, or an error.
 */
std::expected<QByteArray, Error> encrypt(const QByteArray &plaintext,
                                         const QString &password);

/**
 * @brief Decrypt an encrypted configuration with a password.
 * @param data Encrypted file content.
 * @param password Password.
 * @return The plaintext, or an error.
 */
std::expected<QByteArray, Error> decrypt(const QByteArray &data,
                                         const QString &password);

} // namespace EncryptedConfig
