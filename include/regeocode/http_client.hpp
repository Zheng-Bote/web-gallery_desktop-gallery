/**
 * SPDX-FileComment: Header file for the HTTP Client.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file http_client.hpp
 * @brief Simple HTTP client Wrapper.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#pragma once

#include <atomic>
#include <memory>
#include <stdexcept>
#include <string>

namespace regeocode {

/**
 * @brief Thrown when a lookup was cancelled through the cancel flag.
 */
class CancelledError : public std::runtime_error {
public:
  using runtime_error::runtime_error;
};

/// Shared cancellation flag; nullptr or a flag that is false means "do not
/// cancel".
using CancelFlag = std::shared_ptr<const std::atomic<bool>>;

/**
 * @brief Structure to hold HTTP response data.
 */
struct HttpResponse {
  long status_code{}; ///< HTTP status code (e.g., 200, 404).
  std::string body;   ///< Response body content.
};

/**
 * @brief Simple HTTP client class.
 */
class HttpClient {
public:
  /**
   * @brief Constructor.
   */
  HttpClient();

  /**
   * @brief Destructor.
   */
  ~HttpClient();

  /**
   * @brief Set the cancellation flag watched during requests.
   *
   * While the flag is set, a running request is aborted by curl and get()
   * throws CancelledError. Without a flag the behaviour is unchanged.
   *
   * @param flag The cancel flag (may be null to cancel nothing).
   */
  void set_cancel_flag(CancelFlag flag);

  /**
   * @brief Performs an HTTP GET request.
   *
   * @param url The URL to request.
   * @param timeout Timeout in seconds. Default is 10.
   * @return HttpResponse The response including status code and body.
   * @throws CancelledError If the cancel flag is set during the request.
   */
  virtual HttpResponse get(const std::string &url, long timeout = 10) const;

private:
  mutable CancelFlag cancel_flag_;
};

} // namespace regeocode
