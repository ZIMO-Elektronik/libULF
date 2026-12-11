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
 * Logger
 *
 * \file    src/log/logger.hpp
 * \author  Jonas Gahlert
 * \date    04.09.2026
 */

#pragma once

#include <format>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include "config.hpp"
#include "formatter/ranges.hpp"

#ifdef ANDROID
#  include <android/log.h>
#  define LOG_TAG "NativeULF"
#  define OUT(...)                                                             \
    __android_log_print(                                                       \
      ANDROID_LOG_DEBUG, LOG_TAG, "%s", std::format(__VA_ARGS__).c_str())
#  define ERR(...)                                                             \
    __android_log_print(                                                       \
      ANDROID_LOG_ERROR, LOG_TAG, "%s", std::format(__VA_ARGS__).c_str())
#else
#  define OUT(...) std::cout << std::format(__VA_ARGS__).c_str() << std::endl;
#  define ERR(...) std::cerr << std::format(__VA_ARGS__).c_str() << std::endl;
#endif

namespace internal::log {

using Level = libulf::log::Level;
using Functor = std::function<void(Level, std::string_view)>;

struct Logger {
  static Logger& get() {
    static Logger instance{};
    return instance;
  }

  void setFunctor(Functor functor) { _functor = std::move(functor); }
  void setLevel(Level level) { _level = level; }

  template<typename... Args>
  void log(Level level, std::format_string<Args...> fmt, Args&&... args) {
    if (level < _level) return;

    if constexpr (!config::log::log_to_stdout && !config::log::log_to_stderr)
      if (!_functor) return;

    std::string message{std::format(fmt, std::forward<Args>(args)...)};
    if constexpr (config::log::log_to_stdout)
      if (level < Level::Warning)
        OUT("[{}] {}", libulf::log::to_string(level), message);

    if constexpr (config::log::log_to_stderr)
      if (level >= Level::Warning)
        ERR("[{}] {}", libulf::log::to_string(level), message);

    if (_functor) _functor(level, message);
  }

private:
  Logger() = default;

  Functor _functor{nullptr};

  Level _level{::internal::config::log::default_log_level};
};

} // namespace internal::log

#define LOG_TRACE(fmt, ...)                                                    \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Trace, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...)                                                    \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Debug, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)                                                     \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Info, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)                                                     \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Warning, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)                                                    \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Error, fmt, ##__VA_ARGS__)
#define LOG_CRITICAL(fmt, ...)                                                 \
  ::internal::log::Logger::get().log(                                          \
    ::internal::log::Level::Critical, fmt, ##__VA_ARGS__)
