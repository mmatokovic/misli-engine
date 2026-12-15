#include "Platform/Win32/GameWindow.h"

#include <windowsx.h>

namespace misli::win32 {

GameWindow::GameWindow(const WindowDesc& desc, InputState& input) : input_(input)
{
    Create(desc);
}

LRESULT GameWindow::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        input_.SetKey(static_cast<KeyCode>(wParam), true);
        break; // fall through to DefWindowProc so Alt+F4 and friends keep working
    case WM_KEYUP:
    case WM_SYSKEYUP: input_.SetKey(static_cast<KeyCode>(wParam), false); break;

    case WM_MOUSEMOVE: input_.SetMousePosition(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)); return 0;
    case WM_LBUTTONDOWN: input_.SetMouseButton(MouseButton::Left, true); return 0;
    case WM_LBUTTONUP: input_.SetMouseButton(MouseButton::Left, false); return 0;
    case WM_RBUTTONDOWN: input_.SetMouseButton(MouseButton::Right, true); return 0;
    case WM_RBUTTONUP: input_.SetMouseButton(MouseButton::Right, false); return 0;
    case WM_MBUTTONDOWN: input_.SetMouseButton(MouseButton::Middle, true); return 0;
    case WM_MBUTTONUP: input_.SetMouseButton(MouseButton::Middle, false); return 0;

    case WM_KILLFOCUS:
        input_.ReleaseAll(); // key-ups that happen in another window never reach us
        break;

    case WM_SIZE: pendingResize_ = Dimensions{LOWORD(lParam), HIWORD(lParam)}; return 0;

    case WM_ERASEBKGND: return 1; // the renderer paints every pixel; erasing would only flicker

    case WM_DESTROY: PostQuitMessage(0); return 0;

    default: break;
    }
    return Window::HandleMessage(message, wParam, lParam);
}

} // namespace misli::win32
