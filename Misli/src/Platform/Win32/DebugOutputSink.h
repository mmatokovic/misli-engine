#pragma once

#include "Misli/Core/Logger.h"

namespace misli::win32 {

/// Sends log lines to the debugger's output window (OutputDebugString).
class DebugOutputSink final : public LogSink {
public:
    void Write(const LogRecord& record) override;
};

} // namespace misli::win32
