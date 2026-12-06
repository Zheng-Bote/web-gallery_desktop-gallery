/**
 * SPDX-FileComment: Implementation of password-based configuration encryption
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file EncryptedConfig.cpp
 * @brief Implementation of password-based configuration encryption.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "EncryptedConfig.hpp"

#include <openssl/core_names.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/params.h>
#include <openssl/rand.h>

#include <array>
#include <cstdint>
#include <memory>

namespace EncryptedConfig {
namespace {

constexpr char kMagic[4] = {'D', 'G', 'G', 'C'};
constexpr std::uint8_t kVersion = 1;
constexpr int kSaltSize = 16;
constexpr int kNonceSize = 12;
constexpr int kTagSize = 16;
constexpr int kKeySize = 32;
constexpr int kHeaderSize = 4 + 1 + 3 * 4 + kSaltSize + kNonceSize;

// Argon2id defaults (RFC 9106, second recommended option).
constexpr std::uint32_t kMemCostKiB = 64 * 1024;
constexpr std::uint32_t kIterations = 3;
constexpr std::uint32_t kLanes = 4;

// Upper bounds for parameters read from a file, to avoid resource exhaustion.
constexpr std::uint32_t kMaxMemCostKiB = 1024 * 1024;
constexpr std::uint32_t kMaxIterations = 16;
constexpr std::uint32_t kMaxLanes = 16;

struct KdfParams {
  std::uint32_t memCostKiB;
  std::uint32_t iterations;
  std::uint32_t lanes;
};

/// RAII wrapper that wipes the key on destruction.
struct Key {
  std::array<unsigned char, kKeySize> bytes{};
  ~Key() { OPENSSL_cleanse(bytes.data(), bytes.size()); }
};

void appendU32(QByteArray &out, std::uint32_t v) {
  out.append(static_cast<char>((v >> 24) & 0xFF));
  out.append(static_cast<char>((v >> 16) & 0xFF));
  out.append(static_cast<char>((v >> 8) & 0xFF));
  out.append(static_cast<char>(v & 0xFF));
}

std::uint32_t readU32(const QByteArray &in, int offset) {
  const auto *p = reinterpret_cast<const unsigned char *>(in.constData());
  return (std::uint32_t{p[offset]} << 24) |
         (std::uint32_t{p[offset + 1]} << 16) |
         (std::uint32_t{p[offset + 2]} << 8) | std::uint32_t{p[offset + 3]};
}

bool paramsInRange(const KdfParams &k) {
  return k.lanes >= 1 && k.lanes <= kMaxLanes && k.iterations >= 1 &&
         k.iterations <= kMaxIterations && k.memCostKiB >= 8 * k.lanes &&
         k.memCostKiB <= kMaxMemCostKiB;
}

bool deriveKey(const QString &password, const unsigned char *salt,
               const KdfParams &k, Key &key) {
  using KdfPtr = std::unique_ptr<EVP_KDF, decltype(&EVP_KDF_free)>;
  using CtxPtr = std::unique_ptr<EVP_KDF_CTX, decltype(&EVP_KDF_CTX_free)>;

  KdfPtr kdf(EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr), &EVP_KDF_free);
  if (!kdf)
    return false;
  CtxPtr ctx(EVP_KDF_CTX_new(kdf.get()), &EVP_KDF_CTX_free);
  if (!ctx)
    return false;

  QByteArray pass = password.toUtf8();
  std::uint32_t lanes = k.lanes;
  std::uint32_t memcost = k.memCostKiB;
  std::uint32_t iterations = k.iterations;
  const OSSL_PARAM params[] = {
      OSSL_PARAM_construct_octet_string(OSSL_KDF_PARAM_PASSWORD, pass.data(),
                                        static_cast<size_t>(pass.size())),
      OSSL_PARAM_construct_octet_string(
          OSSL_KDF_PARAM_SALT, const_cast<unsigned char *>(salt), kSaltSize),
      OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ITER, &iterations),
      OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_LANES, &lanes),
      OSSL_PARAM_construct_uint32(OSSL_KDF_PARAM_ARGON2_MEMCOST, &memcost),
      OSSL_PARAM_construct_end()};

  const bool ok = EVP_KDF_derive(ctx.get(), key.bytes.data(), key.bytes.size(),
                                 params) == 1;
  OPENSSL_cleanse(pass.data(), static_cast<size_t>(pass.size()));
  return ok;
}

using CipherCtxPtr =
    std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

} // namespace

bool isEncrypted(const QByteArray &data) {
  return data.size() >= 4 && data.left(4) == QByteArray(kMagic, 4);
}

std::expected<QByteArray, Error> encrypt(const QByteArray &plaintext,
                                         const QString &password) {
  if (password.isEmpty())
    return std::unexpected(Error::CryptoFailure);

  const KdfParams kdf{kMemCostKiB, kIterations, kLanes};
  std::array<unsigned char, kSaltSize> salt{};
  std::array<unsigned char, kNonceSize> nonce{};
  if (RAND_bytes(salt.data(), kSaltSize) != 1 ||
      RAND_bytes(nonce.data(), kNonceSize) != 1)
    return std::unexpected(Error::CryptoFailure);

  Key key;
  if (!deriveKey(password, salt.data(), kdf, key))
    return std::unexpected(Error::CryptoFailure);

  QByteArray out;
  out.reserve(kHeaderSize + plaintext.size() + kTagSize);
  out.append(kMagic, 4);
  out.append(static_cast<char>(kVersion));
  appendU32(out, kdf.memCostKiB);
  appendU32(out, kdf.iterations);
  appendU32(out, kdf.lanes);
  out.append(reinterpret_cast<const char *>(salt.data()), kSaltSize);
  out.append(reinterpret_cast<const char *>(nonce.data()), kNonceSize);

  CipherCtxPtr ctx(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
  int len = 0;
  if (!ctx ||
      EVP_EncryptInit_ex2(ctx.get(), EVP_aes_256_gcm(), key.bytes.data(),
                          nonce.data(), nullptr) != 1 ||
      EVP_EncryptUpdate(ctx.get(), nullptr, &len,
                        reinterpret_cast<const unsigned char *>(out.constData()),
                        kHeaderSize) != 1)
    return std::unexpected(Error::CryptoFailure);

  out.resize(kHeaderSize + plaintext.size() + kTagSize);
  auto *cipher = reinterpret_cast<unsigned char *>(out.data()) + kHeaderSize;
  if (EVP_EncryptUpdate(
          ctx.get(), cipher, &len,
          reinterpret_cast<const unsigned char *>(plaintext.constData()),
          static_cast<int>(plaintext.size())) != 1)
    return std::unexpected(Error::CryptoFailure);
  int finalLen = 0;
  if (EVP_EncryptFinal_ex(ctx.get(), cipher + len, &finalLen) != 1 ||
      EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_GET_TAG, kTagSize,
                          cipher + plaintext.size()) != 1)
    return std::unexpected(Error::CryptoFailure);

  return out;
}

std::expected<QByteArray, Error> decrypt(const QByteArray &data,
                                         const QString &password) {
  if (!isEncrypted(data))
    return std::unexpected(Error::InvalidFormat);
  if (data.size() < kHeaderSize + kTagSize)
    return std::unexpected(Error::InvalidFormat);
  if (static_cast<std::uint8_t>(data[4]) != kVersion)
    return std::unexpected(Error::UnsupportedParameters);

  const KdfParams kdf{readU32(data, 5), readU32(data, 9), readU32(data, 13)};
  if (!paramsInRange(kdf))
    return std::unexpected(Error::UnsupportedParameters);

  const auto *raw = reinterpret_cast<const unsigned char *>(data.constData());
  const unsigned char *salt = raw + 17;
  const unsigned char *nonce = raw + 17 + kSaltSize;
  const unsigned char *cipher = raw + kHeaderSize;
  const int cipherLen = static_cast<int>(data.size()) - kHeaderSize - kTagSize;

  Key key;
  if (!deriveKey(password, salt, kdf, key))
    return std::unexpected(Error::CryptoFailure);

  CipherCtxPtr ctx(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
  int len = 0;
  if (!ctx ||
      EVP_DecryptInit_ex2(ctx.get(), EVP_aes_256_gcm(), key.bytes.data(),
                          nonce, nullptr) != 1 ||
      EVP_DecryptUpdate(ctx.get(), nullptr, &len, raw, kHeaderSize) != 1)
    return std::unexpected(Error::CryptoFailure);

  QByteArray plain(cipherLen, Qt::Uninitialized);
  auto *out = reinterpret_cast<unsigned char *>(plain.data());
  if (EVP_DecryptUpdate(ctx.get(), out, &len, cipher, cipherLen) != 1 ||
      EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_GCM_SET_TAG, kTagSize,
                          const_cast<unsigned char *>(cipher + cipherLen)) !=
          1) {
    OPENSSL_cleanse(plain.data(), static_cast<size_t>(plain.size()));
    return std::unexpected(Error::CryptoFailure);
  }
  int finalLen = 0;
  if (EVP_DecryptFinal_ex(ctx.get(), out + len, &finalLen) != 1) {
    OPENSSL_cleanse(plain.data(), static_cast<size_t>(plain.size()));
    return std::unexpected(Error::AuthenticationFailed);
  }
  return plain;
}

} // namespace EncryptedConfig
