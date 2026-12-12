#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>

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

const char* level_style(LogLevel level) {
    switch (level) {
    case LogLevel::Trace:
        return style::kDim;
    case LogLevel::Debug:
        return style::kBlue;
    case LogLevel::Info:
        return style::kCyan;
    case LogLevel::Warn:
        return style::kYellow;
    case LogLevel::Error:
        return style::kRed;
    case LogLevel::Fatal:
        return style::kBoldRed;
    }
    return style::kReset;
}

} // namespace

void set_sink(LogSink sink) { current_sink = sink; }

void write_styled(const char* ansi_code, const char* text) {
    if (current_sink == nullptr || text == nullptr) {
        return;
    }
    if (ansi_code != nullptr) {
        current_sink(ansi_code);
    }
    current_sink(text);
    if (ansi_code != nullptr) {
        current_sink(style::kReset);
    }
}

void log(LogLevel level, const char* message) {
    if (current_sink == nullptr) {
        return;
    }
    write_styled(level_style(level), level_name(level));
    current_sink(" ");
    current_sink(message == nullptr ? "(sin mensaje)" : message);
    current_sink("\n");
}

void write_section(const char* title) {
    if (current_sink == nullptr || title == nullptr) {
        return;
    }
    current_sink("\n");
    write_styled(style::kBoldCyan, title);
    current_sink("\n");
}

void write_subsection(const char* title) {
    if (current_sink == nullptr || title == nullptr) {
        return;
    }
    current_sink("\n  ");
    write_styled(style::kBold, title);
    current_sink("\n");
}

void write_ok_prefix() {
    if (current_sink == nullptr) {
        return;
    }
    current_sink("  ");
    write_styled(style::kGreen, "OK");
    current_sink(" ");
}

void write_ok(const char* message) {
    if (current_sink == nullptr) {
        return;
    }
    write_ok_prefix();
    current_sink(message == nullptr ? "(sin mensaje)" : message);
    current_sink("\n");
}

} // namespace minios::debug
