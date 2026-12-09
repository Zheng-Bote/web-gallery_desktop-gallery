/**
 * SPDX-FileComment: Header file for the Core Geocoding logic.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file re_geocode_core.hpp
 * @brief Core classes and structures for Reverse Geocoding.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "regeocode/api_adapter.hpp"
#include "regeocode/http_client.hpp"
#include "regeocode/quota_manager.hpp"

namespace regeocode {

/**
 * @brief Structure representing geographic coordinates.
 */
struct Coordinates {
  double latitude;  ///< Latitude.
  double longitude; ///< Longitude.
};

/**
 * @brief Configuration for a single API.
 */
struct ApiConfig {
  std::string name;         ///< API name.
  std::string uri_template; ///< URI template for requests.
  std::string api_key;      ///< API Key.
  std::string adapter;      ///< Response adapter (INI key Provider).
  std::string type;         ///< API type.
  long timeout = 10;        ///< Request timeout in seconds.
  long daily_limit = 0;     ///< Daily request limit.
  long slowdown = 1;        ///< Minimum seconds between two requests.
};

// NEW: Container for the entire config result
struct Configuration {
  std::unordered_map<std::string, ApiConfig> apis;
  std::string quota_file_path; ///< Empty by default; resolved via
                               ///< resolve_quota_path().
};

/**
 * @brief Resolve the configured quota file against base_dir.
 *
 * Empty -> base_dir / "quota_status.json"; relative -> base_dir /
 * configured; absolute -> unchanged.
 *
 * @param configured The configured quota file path (may be empty).
 * @param base_dir The base directory (e.g. AppDataLocation).
 * @return std::filesystem::path The resolved path.
 */
std::filesystem::path resolve_quota_path(const std::string &configured,
                                         const std::filesystem::path &base_dir);

class ConfigLoader {
public:
  explicit ConfigLoader(std::string ini_path);
  // CHANGE: Returns Configuration struct instead of just the map
  Configuration load() const;

  /**
   * @brief Parse a configuration from INI content held in memory.
   * @param ini_content The INI text.
   * @return The parsed configuration.
   */
  static Configuration parse(const std::string &ini_content);

private:
  std::string ini_path_;
};

class ReverseGeocoder {
public:
  // CHANGE: Constructor now takes quota_file_path
  ReverseGeocoder(
      std::unordered_map<std::string, ApiConfig> configs,
      std::vector<ApiAdapterPtr> adapters,
      std::unique_ptr<HttpClient> http_client = std::make_unique<HttpClient>(),
      const std::filesystem::path &quota_file_path = "quota_status.json");

  /// Maps a country code (e.g. "DE") to the language of the local lookup.
  using LanguageResolver = std::function<std::string(const std::string &)>;

  /**
   * @brief Replace the built-in country-to-language table.
   *
   * Without a resolver (or when it returns an empty string) the built-in
   * table is used. Set it before starting lookups; it must be thread-safe.
   * @param resolver The resolver.
   */
  void set_language_resolver(LanguageResolver resolver);

  /**
   * @brief Set the cancellation flag for lookups.
   *
   * Forwards the flag to the HTTP client and lets throttle() end its wait
   * early: a set flag makes the next lookup call throw CancelledError.
   * @param flag The cancel flag (may be null to cancel nothing).
   */
  void set_cancel_flag(CancelFlag flag);


  /**
   * @brief Performs reverse geocoding using a specific API.
   * @param coords Coordinates to lookup.
   * @param api_name Name of the API to use.
   * @param language_code Language code (default: en).
   * @return AddressResult The result.
   */
  AddressResult reverse_geocode(const Coordinates &coords,
                                const std::string &api_name,
                                const std::string &language_code = "en") const;

  /**
   * @brief Performs reverse geocoding with dual language support.
   * @param coords Coordinates to lookup.
   * @param api_name Name of the API to use.
   * @param user_lang User's preferred language.
   * @return AddressResult The result with dual language info.
   */
  AddressResult
  reverse_geocode_dual_language(const Coordinates &coords,
                                const std::string &api_name,
                                const std::string &user_lang) const;

  /**
   * @brief Performs reverse geocoding and returns JSON.
   * @param coords Coordinates to lookup.
   * @param api_name Name of the API to use.
   * @param lang_override Language override.
   * @return nlohmann::json JSON result.
   */
  nlohmann::json
  reverse_geocode_json(const Coordinates &coords, const std::string &api_name,
                       const std::string &lang_override = "") const;

  /**
   * @brief Performs reverse geocoding with fallback strategy.
   * @param coords Coordinates to lookup.
   * @param priority_list List of APIs to try in order.
   * @param lang_override Language override.
   * @return nlohmann::json JSON result.
   */
  nlohmann::json
  reverse_geocode_fallback(const Coordinates &coords,
                           const std::vector<std::string> &priority_list,
                           const std::string &lang_override = "") const;

  /**
   * @brief Performs batch reverse geocoding.
   * @param coords_list List of coordinates.
   * @param priority_list Priority list of APIs.
   * @param lang_override Language override.
   * @return std::vector<nlohmann::json> List of JSON results.
   */
  std::vector<nlohmann::json>
  batch_reverse_geocode(const std::vector<Coordinates> &coords_list,
                        const std::vector<std::string> &priority_list,
                        const std::string &lang_override = "") const;

private:
  std::unordered_map<std::string, ApiConfig> configs_;
  LanguageResolver language_resolver_;
  std::unordered_map<std::string, ApiAdapterPtr> adapters_;
  std::unique_ptr<HttpClient> http_client_;
  CancelFlag cancel_flag_;

  mutable QuotaManager quota_manager_;

  /**
   * @brief Wait until the API's slowdown interval since its last request has
   * passed, and reserve the next request slot. Thread-safe; blocks the
   * calling (worker) thread.
   * @param cfg Configuration of the API.
   */
  void throttle(const ApiConfig &cfg) const;

  mutable std::mutex throttle_mutex_;
  mutable std::unordered_map<std::string, std::chrono::steady_clock::time_point>
      last_request_;
};

} // namespace regeocode