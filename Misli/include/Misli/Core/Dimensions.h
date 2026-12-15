#pragma once

#include <compare>

namespace misli {

/// Width and height of something rectangular: a window client area, a swap chain, a texture.
struct Dimensions {
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr bool IsEmpty() const noexcept { return width <= 0 || height <= 0; }
    [[nodiscard]] constexpr float AspectRatio() const noexcept
    {
        return height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 0.0f;
    }

    friend constexpr bool operator==(const Dimensions&, const Dimensions&) = default;
};

} // namespace misli
