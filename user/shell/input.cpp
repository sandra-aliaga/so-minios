#include "input.hpp"
namespace minios::shell {
InputEvent LineEditor::push(std::uint8_t character) {
    if (skip_lf) {
        skip_lf = false;
        if (character == '\n') {
            return InputEvent::Ignore;
        }
    }
    if (character == '\r' || character == '\n') {
        skip_lf = character == '\r';
        text[length] = '\0';
        return overflow ? InputEvent::TooLong : InputEvent::Submit;
    }
    if (overflow) {
        return InputEvent::Ignore;
    }
    if (character == 8 || character == 127) {
        if (length == 0) {
            return InputEvent::Ignore;
        }
        text[--length] = '\0';
        return InputEvent::Erase;
    }
    if (character == '\t') {
        character = ' ';
    }
    if (character < 32 || character > 126) {
        return InputEvent::Ignore;
    }
    if (length + 1 >= kLineBytes) {
        overflow = true;
        return InputEvent::Ignore;
    }
    text[length++] = static_cast<char>(character);
    text[length] = '\0';
    return InputEvent::Echo;
}
void LineEditor::reset_line() {
    length = 0;
    text[0] = '\0';
    overflow = false;
}
namespace {
bool equal(const char* a, const char* b) {
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}
bool space(char c) { return c == ' ' || c == '\t'; }
} // namespace
Command parse_line(char* text, std::size_t length) {
    Command command{};
    if (text == nullptr || length >= kLineBytes) {
        command.error = ParseError::InvalidArguments;
        return command;
    }
    text[length] = '\0';
    for (std::size_t i = 0; i < length;) {
        while (i < length && space(text[i])) {
            text[i++] = '\0';
        }
        if (i == length) {
            break;
        }
        if (command.count == kMaxTokens) {
            command.error = ParseError::TooManyArguments;
            return command;
        }
        command.tokens[command.count++] = text + i;
        while (i < length && !space(text[i])) {
            ++i;
        }
    }
    if (command.count == 0) {
        return command;
    }
    const auto* name = command.tokens[0];
    if (equal(name, "help")) {
        command.kind = CommandKind::Help;
    } else if (equal(name, "echo")) {
        command.kind = CommandKind::Echo;
    } else if (equal(name, "id")) {
        command.kind = CommandKind::Id;
    } else if (equal(name, "info")) {
        command.kind = CommandKind::Info;
    } else if (equal(name, "mem")) {
        command.kind = CommandKind::Memory;
    } else if (equal(name, "sched")) {
        command.kind = CommandKind::Scheduler;
    } else if (equal(name, "touch")) {
        command.kind = CommandKind::Touch;
    } else if (equal(name, "write")) {
        command.kind = CommandKind::WriteFile;
    } else if (equal(name, "cat")) {
        command.kind = CommandKind::Cat;
    } else if (equal(name, "ls")) {
        command.kind = CommandKind::List;
    } else if (equal(name, "exit")) {
        command.kind = CommandKind::Exit;
    } else {
        command.error = ParseError::UnknownCommand;
        return command;
    }
    if (command.kind == CommandKind::Echo) {
        return command;
    }
    if (command.kind == CommandKind::Touch || command.kind == CommandKind::Cat ||
        command.kind == CommandKind::WriteFile) {
        if (command.count < 2 || (command.kind != CommandKind::WriteFile && command.count != 2)) {
            command.error = ParseError::InvalidArguments;
        }
        return command;
    }
    if (command.kind != CommandKind::Exit) {
        if (command.count != 1) {
            command.error = ParseError::InvalidArguments;
        }
        return command;
    }
    if (command.count > 2) {
        command.error = ParseError::InvalidArguments;
        return command;
    }
    if (command.count == 2) {
        for (const char* digit = command.tokens[1]; *digit != '\0'; ++digit) {
            if (*digit < '0' || *digit > '9') {
                command.error = ParseError::InvalidArguments;
                return command;
            }
            command.exit_code = command.exit_code * 10 + static_cast<unsigned>(*digit - '0');
            if (command.exit_code > 255) {
                command.error = ParseError::InvalidArguments;
                return command;
            }
        }
    }
    return command;
}
} // namespace minios::shell
