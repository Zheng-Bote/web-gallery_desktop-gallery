/**
 * SPDX-FileComment: Implementation of the HTTP Client.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file http_client.cpp
 * @brief Implementation of the HTTP Client using libcurl.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#include "regeocode/http_client.hpp"
#include <curl/curl.h>
#include <mutex>
#include <string>

namespace regeocode {

namespace {
void ensureCurlInitialized() {
  static std::once_flag curlInitFlag;
  std::call_once(curlInitFlag, []() { curl_global_init(CURL_GLOBAL_DEFAULT); });
}
} // namespace

// --- FIX START: Implement Constructor & Destructor ---
// These were missing and caused the linker error.
HttpClient::HttpClient() { ensureCurlInitialized(); }

HttpClient::~HttpClient() {
  // We could do cleanup here
}
// --- FIX END ----------------------------------------------

// Callback must be defined before use
static size_t WriteCallback(void *contents, size_t size, size_t nmemb,
                            void *userp) {
  size_t total_size = size * nmemb;
  std::string *str = static_cast<std::string *>(userp);
  str->append(static_cast<char *>(contents), total_size);
  return total_size;
}

/// curl progress callback: returns 1 (abort the transfer) once the cancel
/// flag is set. curl calls it about once per second, also while connecting.
static int XferInfoCallback(void *clientp, curl_off_t, curl_off_t, curl_off_t,
                            curl_off_t) {
  const auto *flag = static_cast<const std::atomic<bool> *>(clientp);
  return (flag && flag->load(std::memory_order_relaxed)) ? 1 : 0;
}

void HttpClient::set_cancel_flag(CancelFlag flag) {
  cancel_flag_ = std::move(flag);
}

HttpResponse HttpClient::get(const std::string &url, long timeout) const {
  CURL *curl = curl_easy_init();
  HttpResponse response;
  response.status_code = 0;

  if (curl) {
    std::string response_string;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_string);

    // Timeouts
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, timeout);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout);

    // User Agent
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "regeocode-cpp/1.0");

    // Cancellation: abort a running transfer via the progress callback.
    if (cancel_flag_) {
      curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
      curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, XferInfoCallback);
      curl_easy_setopt(curl, CURLOPT_XFERINFODATA,
                       static_cast<const void *>(cancel_flag_.get()));
    }

    CURLcode res = curl_easy_perform(curl);

    if (res == CURLE_ABORTED_BY_CALLBACK && cancel_flag_ &&
        cancel_flag_->load(std::memory_order_relaxed)) {
      // The cancel flag stopped the transfer; report cancellation, not error.
      curl_easy_cleanup(curl);
      throw CancelledError("HTTP request cancelled");
    }

    if (res != CURLE_OK) {
      response.status_code = 599; // 599 = Network Connect Timeout Error
      response.body = curl_easy_strerror(res);
    } else {
      long http_code = 0;
      curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
      response.status_code = static_cast<int>(http_code);
      response.body = response_string;
    }

    curl_easy_cleanup(curl);
  }
  return response;
}

} // namespace regeocode