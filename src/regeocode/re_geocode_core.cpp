/**
 * SPDX-FileComment: Implementation of the Core Geocoding logic.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file re_geocode_core.cpp
 * @brief Implementation of the Core Geocoding logic.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#include "regeocode/re_geocode_core.hpp"
#include "regeocode/quota_manager.hpp"

#include <algorithm>
#include <fstream>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "regeocode/inja.hpp"
#include <inicpp.h>
#include <nlohmann/json.hpp>

namespace regeocode {

std::filesystem::path resolve_quota_path(const std::string &configured,
                                         const std::filesystem::path &base_dir) {
  if (configured.empty())
    return base_dir / "quota_status.json";
  // The INI is UTF-8: convert explicitly so Windows does not interpret the
  // bytes in the ANSI code page.
  const std::filesystem::path path{
      std::u8string_view(reinterpret_cast<const char8_t *>(configured.data()),
                         configured.size())};
  if (path.is_absolute())
    return path;
  return base_dir / path;
}

namespace {
// ... (Helper functions is_valid_language, language_from_country remain the
// same) ...
bool is_valid_language(const std::string &lang) {
  static const std::unordered_set<std::string> valid = {
      "en", "de",    "fr",    "es", "it", "ar", "ru", "pt", "nl", "pl",
      "zh", "zh-CN", "zh-TW", "ja", "ko", "tr", "sv", "no", "fi"};
  return valid.contains(lang);
}

std::string language_from_country(const std::string &cc_raw) {
  std::string cc = cc_raw;
  for (auto &c : cc)
    c = static_cast<char>(::tolower(c));

  static const std::unordered_map<std::string, std::string> map = {
      {"de", "de"}, {"at", "de"}, {"ch", "de"},    {"ae", "ar"},
      {"sa", "ar"}, {"eg", "ar"}, {"cn", "zh-CN"}, {"tw", "zh-TW"},
      {"jp", "ja"}, {"kr", "ko"}, {"fr", "fr"},    {"es", "es"},
      {"it", "it"}, {"ru", "ru"}, {"pt", "pt"},    {"nl", "nl"}};

  auto it = map.find(cc);
  if (it != map.end())
    return it->second;
  return "en";
}
} // namespace

// -------------------------
// ConfigLoader
// -------------------------

ConfigLoader::ConfigLoader(std::string ini_path)
    : ini_path_(std::move(ini_path)) {}

Configuration ConfigLoader::load() const {
  std::ifstream test(ini_path_);
  if (!test.good()) {
    throw std::runtime_error("INI file not found: " + ini_path_);
  }

  std::stringstream content;
  content << test.rdbuf();
  return parse(content.str());
}

Configuration ConfigLoader::parse(const std::string &ini_content) {
  ini::IniFile ini;
  ini.decode(ini_content);

  Configuration result_config; // The result object

  for (auto &sectionPair : ini) {
    const std::string &sectionName = sectionPair.first;
    ini::IniSection &section = sectionPair.second;

    // Read type
    std::string type = "geocoding";
    if (section.count("type") != 0) {
      type = section["type"].as<std::string>();
    }

    // --- NEW: Global Config Parsing ---
    // If the section is named "config" or has type="config"
    if (sectionName == "config" || type == "config") {
      if (section.count("quota-file")) {
        std::string qf = section["quota-file"].as<std::string>();
        // Remove quotes if present
        if (!qf.empty() && qf.front() == '"' && qf.back() == '"') {
          qf = qf.substr(1, qf.size() - 2);
        }
        result_config.quota_file_path = qf;
      }
      continue; // Do not process as API
    }

    // Skip other non-API sections
    if (type == "strategies" || type == "general") {
      continue;
    }

    // --- API CONFIG ---
    ApiConfig cfg;
    cfg.name = sectionName;
    cfg.type = type;

    if (section.count("daily-limit") != 0) {
      cfg.daily_limit = section["daily-limit"].as<long>();
    } else {
      cfg.daily_limit = 0;
    }

    if (section.count("URI") == 0)
      throw std::runtime_error("Missing URI in API section: " + sectionName);

    if (section.count("API-Key") == 0)
      throw std::runtime_error("Missing API-Key in API section: " +
                               sectionName);

    cfg.uri_template = section["URI"].as<std::string>();
    cfg.api_key = section["API-Key"].as<std::string>();

    // "Provider" selects the response adapter; "Adapter" is the user's
    // display name. Legacy files without "Provider" used "Adapter" for it.
    const char *adapterKey =
        section.count("Provider") != 0 ? "Provider" : "Adapter";
    if (section.count(adapterKey) != 0) {
      cfg.adapter = section[adapterKey].as<std::string>();
      if (!cfg.adapter.empty() && cfg.adapter.front() == '"' &&
          cfg.adapter.back() == '"' && cfg.adapter.size() >= 2) {
        cfg.adapter = cfg.adapter.substr(1, cfg.adapter.size() - 2);
      }
    } else {
      cfg.adapter = sectionName;
    }

    if (section.count("timeout") != 0) {
      cfg.timeout = section["timeout"].as<long>();
    } else {
      cfg.timeout = 10;
    }

    cfg.slowdown = section.count("slowdown") != 0
                       ? section["slowdown"].as<long>()
                       : 1;

    result_config.apis.emplace(sectionName, std::move(cfg));
  }

  return result_config;
}

// -------------------------
// ReverseGeocoder
// -------------------------

ReverseGeocoder::ReverseGeocoder(
    std::unordered_map<std::string, ApiConfig> configs,
    std::vector<ApiAdapterPtr> adapters,
    std::unique_ptr<HttpClient> http_client,
    const std::filesystem::path &quota_file_path) // NEW: Path argument
    : configs_(std::move(configs)), http_client_(std::move(http_client)),
      quota_manager_(quota_file_path) // NEW: Init with path
{

  for (auto &a : adapters) {
    adapters_.emplace(a->name(), std::move(a));
  }
}

void ReverseGeocoder::set_language_resolver(LanguageResolver resolver) {
  language_resolver_ = std::move(resolver);
}

void ReverseGeocoder::set_cancel_flag(CancelFlag flag) {
  cancel_flag_ = flag;
  if (http_client_)
    http_client_->set_cancel_flag(flag);
}

void ReverseGeocoder::throttle(const ApiConfig &cfg) const {
  if (cfg.slowdown <= 0)
    return;
  using Clock = std::chrono::steady_clock;
  Clock::time_point slot;
  {
    std::lock_guard lock(throttle_mutex_);
    const auto now = Clock::now();
    const auto it = last_request_.find(cfg.name);
    slot = it == last_request_.end()
               ? now
               : std::max(now, it->second + std::chrono::seconds(cfg.slowdown));
    last_request_[cfg.name] = slot;
  }
  if (!cancel_flag_) {
    std::this_thread::sleep_until(slot);
    return;
  }
  // Cancellable wait: sleep in steps of at most 100 ms and check the flag,
  // so a cancellation ends the wait within 1 s.
  while (true) {
    if (cancel_flag_->load(std::memory_order_relaxed))
      throw CancelledError("Lookup cancelled while waiting for the rate limit");
    const auto remaining = slot - Clock::now();
    if (remaining <= std::chrono::seconds(0))
      break;
    const auto wait = remaining > std::chrono::milliseconds(100)
                          ? std::chrono::milliseconds(100)
                          : remaining;
    std::this_thread::sleep_for(wait);
  }
}

// ... (Rest of file remains exactly same as before, reverse_geocode etc.) ...
AddressResult
ReverseGeocoder::reverse_geocode(const Coordinates &coords,
                                 const std::string &api_name,
                                 const std::string &language_code) const {
  // ... Code from before ...
  auto it = configs_.find(api_name);
  if (it == configs_.end())
    throw std::runtime_error("Unknown API: " + api_name);
  const auto &cfg = it->second;

  // A cancelled lookup must not consume a quota slot.
  if (cancel_flag_ && cancel_flag_->load(std::memory_order_relaxed))
    throw CancelledError("Lookup cancelled before reserving a quota slot");

  if (!quota_manager_.try_consume(cfg.name, cfg.daily_limit)) {
    throw std::runtime_error("Daily limit exceeded for API: " + cfg.name);
  }

  auto adapter_it = adapters_.find(cfg.adapter);
  if (adapter_it == adapters_.end())
    throw std::runtime_error("No adapter registered for: " + cfg.adapter);
  const auto &adapter = adapter_it->second;

  nlohmann::json params;
  params["latitude"] = coords.latitude;
  params["longitude"] = coords.longitude;
  params["apikey"] = cfg.api_key;
  params["lang"] = language_code;

  inja::Environment env;
  std::string url = env.render(cfg.uri_template, params);

  throttle(cfg);
  auto resp = http_client_->get(url, cfg.timeout);

  if (resp.status_code < 200 || resp.status_code >= 300) {
    throw std::runtime_error("HTTP error: " + std::to_string(resp.status_code));
  }

  return adapter->parse_response(resp.body);
}

// ... (reverse_geocode_dual_language, reverse_geocode_json,
// reverse_geocode_fallback, batch_reverse_geocode remain the same) ... Here for
// safety the implementations, so no linker errors occur:

AddressResult ReverseGeocoder::reverse_geocode_dual_language(
    const Coordinates &coords, const std::string &api_name,
    const std::string &user_lang) const {
  auto it = configs_.find(api_name);
  if (it == configs_.end())
    throw std::runtime_error("Unknown API: " + api_name);
  const auto &cfg = it->second;

  if (cfg.type == "info" || cfg.type == "information") {
    std::string lang = user_lang.empty() ? "en" : user_lang;
    return reverse_geocode(coords, api_name, lang);
  }
  AddressResult result;
  auto en = reverse_geocode(coords, api_name, "en");
  result.address_english = en.address_english;
  result.country_code = en.country_code;
  result.attributes = en.attributes;

  if (!user_lang.empty()) {
    if (is_valid_language(user_lang)) {
      auto local = reverse_geocode(coords, api_name, user_lang);
      result.address_local = local.address_english;
      result.attributes_local = local.attributes;
    } else {
      result.address_local.clear();
    }
    return result;
  }
  if (!en.country_code.empty()) {
    std::string local_lang;
    if (language_resolver_)
      local_lang = language_resolver_(en.country_code);
    if (local_lang.empty())
      local_lang = language_from_country(en.country_code);
    auto local = reverse_geocode(coords, api_name, local_lang);
    result.address_local = local.address_english;
    result.attributes_local = local.attributes;
  } else {
    result.address_local.clear();
  }
  return result;
}

nlohmann::json
ReverseGeocoder::reverse_geocode_json(const Coordinates &coords,
                                      const std::string &api_name,
                                      const std::string &lang_override) const {
  auto it = configs_.find(api_name);
  if (it == configs_.end())
    throw std::runtime_error("Unknown API: " + api_name);
  std::string type = it->second.type;
  AddressResult res =
      reverse_geocode_dual_language(coords, api_name, lang_override);
  nlohmann::json root;
  root["meta"] = {{"api", api_name},
                  {"type", type},
                  {"latitude", coords.latitude},
                  {"longitude", coords.longitude}};
  if (type == "geocoding") {
    root["result"] = {{"address_english", res.address_english},
                      {"address_local", res.address_local},
                      {"country_code", res.country_code}};
    root["result"]["details"] = res.attributes;
    root["result"]["details_local"] = res.attributes_local;
  } else {
    root["result"] = {{"title", res.address_english},
                      {"summary", res.address_local},
                      {"country_code", res.country_code},
                      {"data", res.attributes}};
  }
  return root;
}

nlohmann::json ReverseGeocoder::reverse_geocode_fallback(
    const Coordinates &coords, const std::vector<std::string> &priority_list,
    const std::string &lang_override) const {
  nlohmann::json last_error;
  for (const auto &api_name : priority_list) {
    std::string clean_name = api_name;
    clean_name.erase(0, clean_name.find_first_not_of(' '));
    clean_name.erase(clean_name.find_last_not_of(' ') + 1);
    if (clean_name.empty())
      continue;
    try {
      return reverse_geocode_json(coords, clean_name, lang_override);
    } catch (const CancelledError &) {
      throw; // Cancellation ends the whole lookup; it is not a provider
             // failure and must not be tried against the next provider.
    } catch (const std::exception &e) {
      std::cerr << "[Warning] API '" << clean_name << "' failed: " << e.what()
                << ". Trying next provider...\n";
      last_error = {{"error", "Provider failed"},
                    {"provider", clean_name},
                    {"details", e.what()}};
      continue;
    }
  }
  nlohmann::json error_json;
  error_json["error"] = "All providers failed";
  error_json["last_attempt"] = last_error;
  return error_json;
}

std::vector<nlohmann::json> ReverseGeocoder::batch_reverse_geocode(
    const std::vector<Coordinates> &coords_list,
    const std::vector<std::string> &priority_list,
    const std::string &lang_override) const {
  std::vector<std::future<nlohmann::json>> futures;
  futures.reserve(coords_list.size());
  for (const auto &coord : coords_list) {
    futures.push_back(std::async(std::launch::async,
                                 [this, coord, priority_list, lang_override]() {
                                   return this->reverse_geocode_fallback(
                                       coord, priority_list, lang_override);
                                 }));
  }
  std::vector<nlohmann::json> results;
  results.reserve(coords_list.size());
  for (auto &f : futures) {
    results.push_back(f.get());
  }
  return results;
}

} // namespace regeocode