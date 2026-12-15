#include "Platform/Win32/MessageLoop.h"

#include "Platform/Win32/HResult.h"

namespace misli::win32 {
namespace {

thread_local std::exception_ptr g_windowProcException;

} // namespace

void CaptureWindowProcException(std::exception_ptr exception) noexcept
{
    if (!g_windowProcException) {
        g_windowProcException = std::move(exception); // keep the first one: it is the cause
    }
}

void RethrowWindowProcException()
{
    if (g_windowProcException) {
        std::rethrow_exception(std::exchange(g_windowProcException, nullptr));
    }
}

std::optional<int> PumpMessages()
{
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            return static_cast<int>(message.wParam);
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
        RethrowWindowProcException();
    }
    return std::nullopt;
}

MessageWaiter::MessageWaiter()
{
    timer_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (timer_ == nullptr) {
        // High-resolution timers need Windows 10 1803+; fall back to a normal one.
        timer_ = CreateWaitableTimerExW(nullptr, nullptr, 0, TIMER_ALL_ACCESS);
    }
    if (timer_ == nullptr) {
        ThrowLastError("CreateWaitableTimerExW");
    }
}

MessageWaiter::~MessageWaiter()
{
    CloseHandle(timer_);
}

void MessageWaiter::Wait(std::chrono::nanoseconds timeout) noexcept
{
    if (timeout <= std::chrono::nanoseconds::zero()) {
        return;
    }
    LARGE_INTEGER dueTime{};
    dueTime.QuadPart = -static_cast<LONGLONG>(timeout.count() / 100); // relative, in 100 ns units
    if (!SetWaitableTimer(timer_, &dueTime, 0, nullptr, nullptr, FALSE)) {
        return;
    }
    MsgWaitForMultipleObjectsEx(1, &timer_, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}

} // namespace misli::win32
