/**
 * Copyright (C) 2026 ZIMO Elektronik
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <https://gnu.org>.
 *
 *
 *
 *
 *
 * Log level definition
 *
 * \file    include/ulf/cpp/level.hpp
 * \author  Jonas Gahlert
 * \date    01.12.2026
 */

#pragma once

#include <string_view>

namespace libulf::log {

/**
 * Log Level
 *
 */
enum class Level : int {
  Trace = 0,    ///< Detailed diagnostic, can contain e.g. byte-dumps ...
  Debug = 1,    ///< Diagnostic e.g. API call trace, paths, ...
  Info = 2,     ///< "Normal" events
  Warning = 3,  ///< Unexpected events, e.g. slow speed
  Error = 4,    ///< Concrete error
  Critical = 5, ///< Critical error, may result in a crash
};

[[nodiscard]] constexpr std::string_view to_string(Level level) noexcept {
  using std::operator""sv;
  switch (level) {
    case Level::Trace: return "Trace"sv;
    case Level::Debug: return "Debug"sv;
    case Level::Info: return "Info"sv;
    case Level::Warning: return "Warning"sv;
    case Level::Error: return "Error"sv;
    case Level::Critical: return "Critical"sv;
    default: return "Unknown"sv;
  }
}

} // namespace libulf::log
