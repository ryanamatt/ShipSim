// src/core/color.hpp

#pragma once

#include <cstdint>

#include "raylib.h"

enum class Colors : std::uint32_t {
    BritishRed     = 0xC8102E,
    SpanishYellow  = 0xF1BF00,
    SeaColor       = 0x1c5478,
    RayWhite       = 0xF5F5F5,
    LightGray      = 0xC8C8C8,
    DarkGray       = 0x505050,
    SignalRed      = 0xE62937,
    SkyBlue        = 0x66BFFF,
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

