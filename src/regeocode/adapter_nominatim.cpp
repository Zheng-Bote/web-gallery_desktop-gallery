/**
 * SPDX-FileComment: Implementation of the Nominatim API adapter.
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file adapter_nominatim.cpp
 * @brief Implementation of the Nominatim Reverse Geocoding API adapter.
 * @version 0.1.0
 * @date 2026-02-14
 *
 * @author ZHENG Robert
 * @license MIT License
 */

#include "regeocode/adapter_nominatim.hpp"

#include <nlohmann/json.hpp>

namespace regeocode {

AddressResult
NominatimAdapter::parse_response(const std::string &response_body) const {
  nlohmann::json j = nlohmann::json::parse(response_body);

  AddressResult res;
  res.raw_json = response_body;

  if (j.contains("display_name")) {
    res.address_english = j["display_name"].get<std::string>();
    res.address_local = res.address_english;
  }

  if (j.contains("address") && j["address"].is_object()) {
    const auto &address = j["address"];
    res.country_code = first_string(address, {"country_code"});
    res.attributes["country"] = first_string(address, {"country"});
    res.attributes["state"] = first_string(address, {"state"});
    res.attributes["city"] = first_string(address, {"city", "town", "village"});
  }

  return res;
}

} // namespace regeocode
