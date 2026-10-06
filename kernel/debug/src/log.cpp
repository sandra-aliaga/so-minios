#include <minios/debug/log.hpp>

namespace minios::debug {
namespace {

LogSink current_sink = nullptr;

const char* level_name(LogLevel level) {
    switch (level) {
    case LogLevel::Trace:
        return "TRACE";
    case LogLevel::Debug:
        return "DEBUG";
    case LogLevel::Info:
        return "INFO";
    case LogLevel::Warn:
        return "WARN";
    case LogLevel::Error:
        return "ERROR";
    case LogLevel::Fatal:
        return "FATAL";
    }
    return "UNKNOWN";
}

} // namespace

void set_sink(LogSink sink) { current_sink = sink; }

void log(LogLevel level, const char* message) {
    if (current_sink == nullptr) {
        return;
    }
    current_sink("[");
    current_sink(level_name(level));
    current_sink("] ");
    current_sink(message == nullptr ? "(sin mensaje)" : message);
    current_sink("\n");
}

} // namespace minios::debug
