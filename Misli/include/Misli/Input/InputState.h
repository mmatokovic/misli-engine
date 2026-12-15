#pragma once

#include <bitset>
#include <cstdint>

namespace misli {

using KeyCode = std::uint8_t;

/// Key codes. They match the Win32 virtual-key codes; letters and digits are their ASCII values.
namespace Keys {
inline constexpr KeyCode Backspace = 0x08;
inline constexpr KeyCode Tab = 0x09;
inline constexpr KeyCode Enter = 0x0D;
inline constexpr KeyCode Shift = 0x10;
inline constexpr KeyCode Control = 0x11;
inline constexpr KeyCode Alt = 0x12;
inline constexpr KeyCode Escape = 0x1B;
inline constexpr KeyCode Space = 0x20;
inline constexpr KeyCode Left = 0x25;
inline constexpr KeyCode Up = 0x26;
inline constexpr KeyCode Right = 0x27;
inline constexpr KeyCode Down = 0x28;
inline constexpr KeyCode F1 = 0x70;
inline constexpr KeyCode F11 = 0x7A;

/// Key code of a letter or digit: Keys::Of('w'), Keys::Of('3').
[[nodiscard]] constexpr KeyCode Of(char c) noexcept
{
    return static_cast<KeyCode>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
}
} // namespace Keys

enum class MouseButton : std::uint8_t { Left, Right, Middle };

struct MousePosition {
    int x = 0;
    int y = 0;
    friend constexpr bool operator==(const MousePosition&, const MousePosition&) = default;
};

/// Keyboard and mouse state. The platform layer writes it, game code reads it.
///
/// "Pressed" and "released" are edges: they stay set until EndFrame(). The engine calls
/// EndFrame() only after a frame that ran at least one update, so a quick tap is never
/// lost, even if it starts and ends between two updates.
class InputState {
public:
    void SetKey(KeyCode key, bool down) noexcept;
    void SetMouseButton(MouseButton button, bool down) noexcept;
    void SetMousePosition(int x, int y) noexcept { mouse_ = {x, y}; }

    /// Releases everything, e.g. when the window loses focus and key-ups would be missed.
    void ReleaseAll() noexcept;

    /// Clears the pressed/released edges.
    void EndFrame() noexcept;

    [[nodiscard]] bool IsKeyDown(KeyCode key) const noexcept { return keys_.down[key]; }
    [[nodiscard]] bool WasKeyPressed(KeyCode key) const noexcept { return keys_.pressed[key]; }
    [[nodiscard]] bool WasKeyReleased(KeyCode key) const noexcept { return keys_.released[key]; }

    [[nodiscard]] bool IsMouseButtonDown(MouseButton b) const noexcept { return buttons_.down[Index(b)]; }
    [[nodiscard]] bool WasMouseButtonPressed(MouseButton b) const noexcept { return buttons_.pressed[Index(b)]; }
    [[nodiscard]] bool WasMouseButtonReleased(MouseButton b) const noexcept { return buttons_.released[Index(b)]; }

    [[nodiscard]] MousePosition Mouse() const noexcept { return mouse_; }

private:
    template <std::size_t N>
    struct Buttons {
        std::bitset<N> down;
        std::bitset<N> pressed;
        std::bitset<N> released;

        void Set(std::size_t i, bool isDown) noexcept;
        void ReleaseAll() noexcept;
        void EndFrame() noexcept;
    };

    static constexpr std::size_t Index(MouseButton b) noexcept { return static_cast<std::size_t>(b); }

    Buttons<256> keys_;
    Buttons<3> buttons_;
    MousePosition mouse_;
};

} // namespace misli
