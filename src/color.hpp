// src/color.hpp

#pragma once

#include <cstdint>

#include "raylib.h"

enum class Colors : std::uint32_t {
    BritishRed     = 0xC8102E,
    SpanishYellow  = 0xF1BF00,
};

inline Color to_raylib_color(Colors c, std::uint8_t alpha = 255) {
    const auto rgb = static_cast<std::uint32_t>(c);
    return Color{
        .r = static_cast<unsigned char>((rgb >> 16U) & 0xFFU),
        .g = static_cast<unsigned char>((rgb >> 8U) & 0xFFU),
        .b = static_cast<unsigned char>(rgb & 0xFFU),
        .a = alpha,
    };
}

