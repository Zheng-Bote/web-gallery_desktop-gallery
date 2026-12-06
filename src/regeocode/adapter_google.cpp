/**
 * SPDX-FileComment: Implementation of the Google Maps API adapter.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file adapter_google.cpp
 * @brief Implementation of the Google Maps Geocoding API adapter.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#include "regeocode/adapter_google.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace regeocode {

AddressResult
GoogleAdapter::parse_response(const std::string &response_body) const {
  nlohmann::json j = nlohmann::json::parse(response_body);

  AddressResult res;
  res.raw_json = response_body;

  if (j.contains("results") && !j["results"].empty()) {
    const auto &first = j["results"][0];

    if (first.contains("formatted_address")) {
      res.address_english = first["formatted_address"].get<std::string>();
      res.address_local = res.address_english;
    }

    if (first.contains("address_components")) {
      for (const auto &comp : first["address_components"]) {
        if (!comp.contains("types") || !comp.contains("short_name"))
          continue;

        const auto &types = comp["types"];
        const auto hasType = [&types](const char *type) {
          return std::find(types.begin(), types.end(), type) != types.end();
        };
        if (hasType("country")) {
          res.country_code = comp["short_name"].get<std::string>();
          res.attributes["country"] = first_string(comp, {"long_name"});
        }
        if (hasType("administrative_area_level_1"))
          res.attributes["state"] = first_string(comp, {"long_name"});
        if (hasType("locality"))
          res.attributes["city"] = first_string(comp, {"long_name"});
      }
    }
  }

  return res;
}

} // namespace regeocode
