#include "input.hpp"
#include <minios/user/calls.hpp>
namespace {
using namespace minios;
void write_bytes(const char* text, std::size_t bytes) {
    while (bytes != 0) {
        const auto count = bytes > user::kMaxTransfer ? user::kMaxTransfer : bytes;
        const auto result = user::write(text, count);
        if (result == static_cast<std::int64_t>(user::Error::Again)) {
            continue;
        }
        if (result <= 0 || static_cast<std::uint64_t>(result) > count) {
            user::exit_thread(1);
        }
        text += result;
        bytes -= static_cast<std::size_t>(result);
    }
}
void put(const char* text) {
    std::size_t size = 0;
    while (text[size] != '\0') {
        ++size;
    }
    write_bytes(text, size);
}
void number(std::uint64_t value) {
    char digits[20];
    unsigned index = sizeof(digits);
    do {
        digits[--index] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0);
    write_bytes(digits + index, sizeof(digits) - index);
}
void field(const char* label, std::uint64_t value) {
    put(label);
    number(value);
}
void execute(const shell::Command& command) {
    if (command.error != shell::ParseError::None) {
        if (command.error == shell::ParseError::UnknownCommand) {
            put("Error: comando desconocido. Use help.\r\n");
        } else if (command.error == shell::ParseError::TooManyArguments) {
            put("Error: demasiados argumentos (max 5 tokens).\r\n");
        } else {
            put("Error: argumentos invalidos. Use help.\r\n");
        }
        return;
    }
    switch (command.kind) {
    case shell::CommandKind::Empty:
        return;
    case shell::CommandKind::Help:
        put("Comandos: help | echo [texto...] | id | info | mem | sched | exit [0..255]\r\n");
        return;
    case shell::CommandKind::Echo:
        for (unsigned i = 1; i < command.count; ++i) {
            if (i != 1) {
                put(" ");
            }
            put(command.tokens[i]);
        }
        put("\r\n");
        return;
    case shell::CommandKind::Exit:
        field("Salida: ", command.exit_code);
        put("\r\n");
        user::exit_thread(command.exit_code);
    case shell::CommandKind::Id: {
        const auto pid = user::process_id();
        const auto tid = user::thread_id();
        if (pid < 0 || tid < 0) {
            put("Error: IDs no disponibles.\r\n");
            return;
        }
        field("pid=", pid);
        field(" tid=", tid);
        put("\r\n");
        return;
    }
    default:
        break;
    }
    user::SystemInfo info{};
    if (user::system_info(info) != 0 || info.abi_version != user::kAbiVersion ||
        info.byte_size != sizeof(info)) {
        put("Error: estado no disponible.\r\n");
        return;
    }
    if (command.kind == shell::CommandKind::Info) {
        field("abi=", info.abi_version);
        field(" procesos=", info.process_count);
        field(" threads=", info.thread_count);
        field(" llamadas=", info.syscall_calls);
        field(" reintentos/errores=", info.syscall_errors);
    } else if (command.kind == shell::CommandKind::Memory) {
        field("paginas total=", info.total_pages);
        field(" libres=", info.free_pages);
        field(" asignadas=", info.allocated_pages);
    } else {
        field("threads runnable=", info.runnable_threads);
        field(" running=", info.running_threads);
        field(" blocked=", info.blocked_threads);
        field(" ticks=", info.timer_ticks);
        field(" hz=", info.timer_frequency);
    }
    put("\r\n");
}
} // namespace
extern "C" void shell_main() {
    put("MiniOS shell (CPL 3)\r\n");
    minios::shell::LineEditor editor{};
    put("minios> ");
    for (;;) {
        std::uint8_t character = 0;
        const auto read = minios::user::read(&character, 1);
        if (read == static_cast<std::int64_t>(minios::user::Error::Again)) {
            continue;
        }
        if (read != 1) {
            minios::user::exit_thread(1);
        }
        const auto event = editor.push(character);
        if (event == minios::shell::InputEvent::Echo) {
            const auto byte = editor.text[editor.length - 1];
            write_bytes(&byte, 1);
        } else if (event == minios::shell::InputEvent::Erase) {
            put("\b \b");
        } else if (event == minios::shell::InputEvent::Submit ||
                   event == minios::shell::InputEvent::TooLong) {
            put("\r\n");
            if (event == minios::shell::InputEvent::TooLong) {
                put("Error: linea demasiado larga (max 63).\r\n");
            } else {
                execute(minios::shell::parse_line(editor.text, editor.length));
            }
            editor.reset_line();
            put("minios> ");
        }
    }
}
