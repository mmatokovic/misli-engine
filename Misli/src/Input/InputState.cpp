#include "Misli/Input/InputState.h"

namespace misli {

template <std::size_t N>
void InputState::Buttons<N>::Set(std::size_t i, bool isDown) noexcept
{
    if (isDown && !down[i]) {
        pressed.set(i); // key auto-repeat sends more key-downs; only the first one is a press
    } else if (!isDown && down[i]) {
        released.set(i);
    }
    down.set(i, isDown);
}

template <std::size_t N>
void InputState::Buttons<N>::ReleaseAll() noexcept
{
    released |= down;
    down.reset();
}

template <std::size_t N>
void InputState::Buttons<N>::EndFrame() noexcept
{
    pressed.reset();
    released.reset();
}

void InputState::SetKey(KeyCode key, bool down) noexcept
{
    keys_.Set(key, down);
}

void InputState::SetMouseButton(MouseButton button, bool down) noexcept
{
    buttons_.Set(Index(button), down);
}

void InputState::ReleaseAll() noexcept
{
    keys_.ReleaseAll();
    buttons_.ReleaseAll();
}

void InputState::EndFrame() noexcept
{
    keys_.EndFrame();
    buttons_.EndFrame();
}

} // namespace misli
