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
 * Range formatter
 *
 * \file    src/log/formatter/ranges.hpp
 * \author  Jonas Gahlert
 * \date    04.09.2026
 */

#pragma once

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <format>
#include <ranges>

template<typename T>
requires std::constructible_from<T, std::span<uint8_t const>>
struct std::formatter<T, char> {
  constexpr auto parse(std::format_parse_context& ctx) {
    return _elem_formatter.parse(ctx);
  }

  auto format(T const& container, std::format_context& ctx) const {
    std::span<uint8_t const> sp{container};

    auto out{ctx.out()};
    out = std::format_to(out, "[");

    out = _elem_formatter.format(static_cast<int>(sp.front()), ctx);
    std::ranges::for_each(sp.subspan(1u), [this, &ctx, &out](uint8_t const v) {
      std::format_to(out, ", ");
      out = _elem_formatter.format(v, ctx);
    });

    return std::format_to(out, "]");
  }

private:
  std::formatter<int, char> _elem_formatter;
};
