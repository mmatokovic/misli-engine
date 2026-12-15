#pragma once

#include <chrono>
#include <exception>
#include <optional>
#include <windows.h>

namespace misli::win32 {

/// Dispatches every pending message for this thread.
/// Returns the exit code once WM_QUIT arrives, std::nullopt otherwise.
/// Rethrows any exception a window procedure captured while dispatching.
[[nodiscard]] std::optional<int> PumpMessages();

/// Remembers an exception from inside a window procedure (see Window).
void CaptureWindowProcException(std::exception_ptr exception) noexcept;
/// Rethrows and clears the captured exception, if there is one.
void RethrowWindowProcException();

/// Sleeps until a message arrives or the timeout passes, whichever is first. Uses a
/// high-resolution waitable timer, so a 60 Hz loop stays smooth without burning a CPU core.
class MessageWaiter {
public:
    MessageWaiter();
    ~MessageWaiter();

    MessageWaiter(const MessageWaiter&) = delete;
    MessageWaiter& operator=(const MessageWaiter&) = delete;

    void Wait(std::chrono::nanoseconds timeout) noexcept;

private:
    HANDLE timer_ = nullptr;
};

} // namespace misli::win32
