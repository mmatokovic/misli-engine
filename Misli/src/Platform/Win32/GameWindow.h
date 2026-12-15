#pragma once

#include "Misli/Input/InputState.h"
#include "Platform/Win32/Window.h"

#include <optional>
#include <utility>

namespace misli::win32 {

/// The main game window: feeds keyboard and mouse into an InputState, reports resizes,
/// and ends the message loop (WM_QUIT) when the user closes it.
class GameWindow final : public Window {
public:
    GameWindow(const WindowDesc& desc, InputState& input);

    /// The newest client size since the last call, if the window was resized.
    [[nodiscard]] std::optional<Dimensions> TakeResize() noexcept
    {
        return std::exchange(pendingResize_, std::nullopt);
    }

protected:
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    InputState& input_;
    std::optional<Dimensions> pendingResize_;
};

} // namespace misli::win32
