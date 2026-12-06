/**
 * SPDX-FileComment: Implementation of the API response adapter registry
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file adapter_registry.cpp
 * @brief Implementation of the API response adapter registry.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "regeocode/adapter_registry.hpp"

#include "regeocode/adapter_bing.hpp"
#include "regeocode/adapter_geonames_timezone.hpp"
#include "regeocode/adapter_google.hpp"
#include "regeocode/adapter_nominatim.hpp"
#include "regeocode/adapter_opencage.hpp"

#include <functional>

namespace regeocode {
namespace {

struct Registration {
  std::string type;                      ///< API type served by the adapter.
  std::function<ApiAdapterPtr()> create; ///< Factory.
};

/// Register new adapters here.
const std::vector<Registration> &registry() {
  static const std::vector<Registration> entries = {
      {"geocoding", [] { return std::make_unique<NominatimAdapter>(); }},
      {"geocoding", [] { return std::make_unique<GoogleAdapter>(); }},
      {"geocoding", [] { return std::make_unique<OpenCageAdapter>(); }},
      {"geocoding", [] { return std::make_unique<BingAdapter>(); }},
      {"info", [] { return std::make_unique<GeoNamesTimezoneAdapter>(); }},
  };
  return entries;
}

} // namespace

std::vector<ApiAdapterPtr> create_adapters() {
  std::vector<ApiAdapterPtr> adapters;
  for (const auto &entry : registry())
    adapters.push_back(entry.create());
  return adapters;
}

std::vector<std::string> adapter_names(const std::string &type) {
  std::vector<std::string> names;
  for (const auto &entry : registry()) {
    if (entry.type == type)
      names.push_back(entry.create()->name());
  }
  return names;
}

} // namespace regeocode
