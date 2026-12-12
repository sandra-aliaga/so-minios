#include "input.hpp"
#include <minios/user/calls.hpp>
namespace {
using namespace minios;
// Saludo y prompt en color ANSI clásico; la entrada del usuario mantiene el color por defecto.
constexpr const char* kGreeting = "\x1b[1;36mMiniOS shell (CPL 3)\x1b[0m\r\n";
constexpr const char* kPrompt = "\x1b[32mminios>\x1b[0m ";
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
std::size_t length(const char* text) {
    std::size_t count = 0;
    while (text[count] != '\0') {
        ++count;
    }
    return count;
}
void file_result(std::int64_t result) {
    if (result >= 0) {
        put("OK\r\n");
        return;
    }
    put("Error archivo: ");
    const char* message = "operacion no disponible";
    if (result == static_cast<std::int64_t>(user::Error::NotFound)) {
        message = "no existe";
    } else if (result == static_cast<std::int64_t>(user::Error::AlreadyExists)) {
        message = "ya existe";
    } else if (result == static_cast<std::int64_t>(user::Error::NoSpace)) {
        message = "volumen lleno";
    } else if (result == static_cast<std::int64_t>(user::Error::NoMemory)) {
        message = "sin memoria";
    } else if (result == static_cast<std::int64_t>(user::Error::Again)) {
        message = "recurso ocupado";
    } else if (result == static_cast<std::int64_t>(user::Error::InvalidArgument)) {
        message = "ruta invalida";
    }
    put(message);
    put("\r\n");
}
void file_command(const shell::Command& command) {
    if (command.kind == shell::CommandKind::List) {
        for (std::size_t i = 0; i <= fs::kMaxFiles; ++i) {
            fs::DirectoryEntry entry{};
            const auto result = user::file_list(i, entry);
            if (result == 0) {
                if (i == 0) {
                    put("No hay archivos creados.\r\n");
                }
                return;
            }
            if (result != 1) {
                file_result(result);
                return;
            }
            put(entry.name);
            field(" bytes=", entry.byte_size);
            put("\r\n");
        }
        return;
    }
    const auto* path = command.tokens[1];
    const auto path_length = length(path);
    if (command.kind == shell::CommandKind::Touch) {
        file_result(user::file_create(path, path_length));
    } else if (command.kind == shell::CommandKind::Cat) {
        char buffer[fs::kMaxFileBytes]{};
        const auto result = user::file_read(path, path_length, buffer, sizeof(buffer));
        if (result < 0) {
            file_result(result);
            return;
        }
        write_bytes(buffer, static_cast<std::size_t>(result));
        put("\r\n");
    } else {
        char buffer[shell::kLineBytes]{};
        std::size_t size = 0;
        for (unsigned i = 2; i < command.count; ++i) {
            if (i != 2) {
                buffer[size++] = ' ';
            }
            for (const char* c = command.tokens[i]; *c != '\0'; ++c) {
                buffer[size++] = *c;
            }
        }
        file_result(user::file_write(path, path_length, buffer, size));
    }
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
    if (command.kind == shell::CommandKind::Touch ||
        command.kind == shell::CommandKind::WriteFile || command.kind == shell::CommandKind::Cat ||
        command.kind == shell::CommandKind::List) {
        file_command(command);
        return;
    }
    switch (command.kind) {
    case shell::CommandKind::Empty:
        return;
    case shell::CommandKind::Help:
        put("MINIOS(1)\r\n\r\nCOMANDOS\r\n"
            "  help - Muestra esta ayuda.\r\n"
            "  echo [texto] - Imprime hasta 4 palabras.\r\n"
            "  id - Muestra el PID y TID.\r\n"
            "  info - Resume el sistema.\r\n"
            "  mem - Muestra el uso de memoria.\r\n"
            "  sched - Muestra hilos y ticks.\r\n"
            "  exit [codigo] - Sale con 0 a 255 (por defecto 0).\r\n"
            "\r\nARCHIVOS\r\n"
            "  ls - Lista archivos y tamanos.\r\n"
            "  touch /nombre - Crea un archivo.\r\n"
            "  cat /nombre - Lee el contenido.\r\n"
            "  write /nombre [texto] - Reemplaza con hasta 3 palabras.\r\n"
            "    Sin texto, vacia el archivo.\r\n"
            "\r\n[ ] indica un argumento opcional.\r\n");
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
    put(kGreeting);
    minios::shell::LineEditor editor{};
    put(kPrompt);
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
            put(kPrompt);
        }
    }
}
