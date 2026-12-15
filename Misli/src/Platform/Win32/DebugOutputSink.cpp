#include "Platform/Win32/DebugOutputSink.h"

#include "Platform/Win32/StringConvert.h"

#include <windows.h>

namespace misli::win32 {

void DebugOutputSink::Write(const LogRecord& record)
{
    OutputDebugStringW(ToWide(FormatLogLine(record) + '\n').c_str());
}

} // namespace misli::win32
