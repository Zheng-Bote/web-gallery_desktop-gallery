/**
 * SPDX-FileComment: Registry of the available API response adapters
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file adapter_registry.hpp
 * @brief Registry of the available API response adapters.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include "api_adapter.hpp"

#include <string>
#include <vector>

namespace regeocode {

/**
 * @brief Create one instance of every registered adapter.
 *
 * This is the single place where adapters are registered; a new provider
 * needs an @ref ApiAdapter implementation and one entry in the registry.
 *
 * @return All registered adapters.
 */
std::vector<ApiAdapterPtr> create_adapters();

/**
 * @brief Names of the registered adapters of one API type.
 * @param type API type, e.g. "geocoding" or "info".
 * @return Adapter names in registration order.
 */
std::vector<std::string> adapter_names(const std::string &type);

} // namespace regeocode
