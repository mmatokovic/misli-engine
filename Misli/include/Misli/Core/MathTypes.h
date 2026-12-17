#pragma once

namespace misli {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    [[nodiscard]] constexpr Vec2 operator+(Vec2 other) const noexcept { return {x + other.x, y + other.y}; }
    [[nodiscard]] constexpr Vec2 operator-(Vec2 other) const noexcept { return {x - other.x, y - other.y}; }
    [[nodiscard]] constexpr Vec2 operator*(float scalar) const noexcept { return {x * scalar, y * scalar}; }
    friend constexpr bool operator==(const Vec2&, const Vec2&) = default;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    [[nodiscard]] constexpr Vec3 operator+(Vec3 other) const noexcept
    {
        return {x + other.x, y + other.y, z + other.z};
    }
    [[nodiscard]] constexpr Vec3 operator-(Vec3 other) const noexcept
    {
        return {x - other.x, y - other.y, z - other.z};
    }
    [[nodiscard]] constexpr Vec3 operator*(float scalar) const noexcept
    {
        return {x * scalar, y * scalar, z * scalar};
    }
    friend constexpr bool operator==(const Vec3&, const Vec3&) = default;
};

/// Axis-aligned rectangle whose right and bottom edges are exclusive.
struct Rect {
    Vec2 position;
    Vec2 size;

    [[nodiscard]] constexpr bool IsEmpty() const noexcept { return size.x <= 0.0f || size.y <= 0.0f; }
    [[nodiscard]] constexpr bool Contains(Vec2 point) const noexcept
    {
        return !IsEmpty() && point.x >= position.x && point.y >= position.y && point.x < position.x + size.x &&
               point.y < position.y + size.y;
    }
    friend constexpr bool operator==(const Rect&, const Rect&) = default;
};

} // namespace misli
