// src/core/vec.hpp

#pragma once

#include <cmath>
#include <ostream>

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    friend std::ostream &operator<<(std::ostream &os, const Vec2 &vec) {
        os << "{x=" << vec.x << ", y=" << vec.y << "}";
        return os;
    }

    // --- Unary ---

    [[nodiscard]] constexpr Vec2 operator-() const noexcept {
        return {.x=-x, .y=-y};
    }

    // --- Addition ---

    constexpr Vec2 &operator+=(const Vec2 &other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    constexpr Vec2 &operator+=(double scalar) {
        x += scalar;
        y += scalar;
        return *this;
    }
    friend constexpr Vec2 operator+(Vec2 lhs, const Vec2 &rhs) {
        lhs += rhs;
        return lhs;
    }
    friend constexpr Vec2 operator+(Vec2 lhs, double scalar) {
        lhs += scalar;
        return lhs;
    }

    // --- Subtraction ---

    constexpr Vec2 &operator-=(const Vec2 &other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    constexpr Vec2 &operator-=(double scalar) {
        x -= scalar;
        y -= scalar;
        return *this;
    }
    friend constexpr Vec2 operator-(Vec2 lhs, const Vec2 &rhs) {
        lhs -= rhs;
        return lhs;
    }
    friend constexpr Vec2 operator-(Vec2 lhs, double scalar) {
        lhs -= scalar;
        return lhs;
    }

    // --- Multiplication ---

    constexpr Vec2 &operator*=(const Vec2 &other) {
        x *= other.x;
        y *= other.y;
        return *this;
    }
    constexpr Vec2 &operator*=(double scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }
    friend constexpr Vec2 operator*(Vec2 lhs, const Vec2 &rhs) {
        lhs *= rhs;
        return lhs;
    }
    friend constexpr Vec2 operator*(Vec2 lhs, double scalar) {
        lhs *= scalar;
        return lhs;
    }
    friend constexpr Vec2 operator*(double scalar, Vec2 rhs) {
        rhs *= scalar;
        return rhs;
    }

    // --- Division ---

    constexpr Vec2 &operator/=(const Vec2 &other) {
        x = (other.x == 0.0) ? 0.0 : (x / other.x);
        y = (other.y == 0.0) ? 0.0 : (y / other.y);
        return *this;
    }

    constexpr Vec2 &operator/=(double scalar) {
        if (scalar == 0.0) {
            x = 0.0;
            y = 0.0;
            return *this;
        }
        x /= scalar;
        y /= scalar;
        return *this;
    }

    friend constexpr Vec2 operator/(Vec2 lhs, const Vec2 &rhs) {
        lhs /= rhs;
        return lhs;
    }

    friend constexpr Vec2 operator/(Vec2 lhs, double scalar) {
        lhs /= scalar;
        return lhs;
    }

    // --- Functions ---

    [[nodiscard]] double length() const { return std::hypot(x, y); }
    [[nodiscard]] constexpr double length_sq() const noexcept { return (x * x) + (y * y); }

    [[nodiscard]] Vec2 normalized() const noexcept {
        const double len = length();
        return (len == 0.0) ? Vec2{} : (*this / len);
    }

    [[nodiscard]] double distance_to(const Vec2 &other) const noexcept {
        return std::hypot(other.x - x, other.y - y);
    }

    [[nodiscard]] double distance_sq_to(const Vec2 &other) const noexcept {
        return (*this - other).length_sq();
    }

    [[nodiscard]] constexpr Vec2 perp() const noexcept {
        return {.x = -y, .y = x}; // 90 deg rotation
    }

    Vec2 &rotate(double angle) {
        const double c = std::cos(angle);
        const double s = std::sin(angle);
        const double new_x = (x * c) - (y * s);
        y = (x * s) + (y * c);
        x = new_x;
        return *this;
    }

    [[nodiscard]] static Vec2 from_angle(double radians) noexcept {
        return {.x = std::cos(radians), .y = std::sin(radians)};
    }

    [[nodiscard]] double dot(const Vec2 &other) const noexcept { 
        return (x * other.x) + (y * other.y); 
    }

    [[nodiscard]] constexpr double cross(const Vec2 &other) const noexcept {
        return (x * other.y) - (y * other.x);
    }
};

