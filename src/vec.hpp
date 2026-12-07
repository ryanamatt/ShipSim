// src/vec.hpp

#pragma once

#include <cmath>
#include <ostream>

struct Vec2 {
    double x = 0.0F;
    double y = 0.0F;

    friend std::ostream &operator<<(std::ostream &os, const Vec2 &vec) {
        os << "{x=" << vec.x << ", y=" << vec.y << "}";
        return os;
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

    Vec2 &rotate(double angle) {
        const double c = std::cos(angle);
        const double s = std::sin(angle);
        const double new_x = (x * c) - (y * s);
        y = (x * s) + (y * c);
        x = new_x;
        return *this;
    }

    [[nodiscard]] double dot(const Vec2 &other) const { return (x * other.x) + (y * other.y); }
};
