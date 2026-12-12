#include <cassert>
#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>
#include <string>

namespace {

std::string captured;

void capture_sink(const char* text) {
    if (text != nullptr) {
        captured += text;
    }
}

void reset_capture() { captured.clear(); }

// Elimina secuencias ANSI SGR ("\x1b[...m") para inspeccionar el texto visible emitido.
std::string strip_ansi(const std::string& text) {
    std::string plain;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\x1b' && i + 1 < text.size() && text[i + 1] == '[') {
            i += 2;
            while (i < text.size() && text[i] != 'm') {
                ++i;
            }
            continue;
        }
        plain.push_back(text[i]);
    }
    return plain;
}

// Comprueba que cada nivel de log se emite con su color ANSI, sin corchetes y con cierre limpio.
void check_log_level(minios::debug::LogLevel level, const char* expected_color,
                     const char* expected_name, const char* message) {
    reset_capture();
    minios::debug::log(level, message);

    const std::string expected_prefix =
        std::string(expected_color) + expected_name + minios::debug::style::kReset + " ";
    const std::string expected_suffix = std::string(message) + "\n";
    const std::string visible = strip_ansi(captured);

    assert(visible.find('[') == std::string::npos);
    assert(visible.find(']') == std::string::npos);
    assert(visible == std::string(expected_name) + " " + expected_suffix);
    assert(captured.rfind(expected_prefix, 0) == 0);
    assert(captured.find(minios::debug::style::kReset) != std::string::npos);
    assert(captured.size() >= expected_suffix.size());
    assert(captured.compare(captured.size() - expected_suffix.size(), expected_suffix.size(),
                            expected_suffix) == 0);
    assert(captured == expected_prefix + expected_suffix);
}

} // namespace

int main() {
    using namespace minios::debug;

    set_sink(capture_sink);

    // Niveles de registro con código ANSI esperado y sin corchetes alrededor del nivel.
    check_log_level(LogLevel::Trace, style::kDim, "TRACE", "traza detallada");
    check_log_level(LogLevel::Debug, style::kBlue, "DEBUG", "estado interno");
    check_log_level(LogLevel::Info, style::kCyan, "INFO", "inicio completado");
    check_log_level(LogLevel::Warn, style::kYellow, "WARN", "condicion limite");
    check_log_level(LogLevel::Error, style::kRed, "ERROR", "fallo recuperable");
    check_log_level(LogLevel::Fatal, style::kBoldRed, "FATAL", "detencion critica");

    // Mensaje nulo en log: debe sustituirse por "(sin mensaje)".
    reset_capture();
    log(LogLevel::Info, nullptr);
    assert(captured == std::string(style::kCyan) + "INFO" + style::kReset + " (sin mensaje)\n");

    // Encabezado de sección principal.
    reset_capture();
    write_section("Demo principal");
    assert(captured ==
           std::string("\n") + style::kBoldCyan + "Demo principal" + style::kReset + "\n");

    // Subsección en negrita con sangría.
    reset_capture();
    write_subsection("Resumen");
    assert(captured == std::string("\n  ") + style::kBold + "Resumen" + style::kReset + "\n");

    // Etiqueta OK sin corchetes en verde clásico.
    reset_capture();
    write_ok_prefix();
    assert(strip_ansi(captured) == "  OK ");
    assert(captured == std::string("  ") + style::kGreen + "OK" + style::kReset + " ");

    reset_capture();
    write_ok("prueba verificada");
    assert(strip_ansi(captured) == "  OK prueba verificada\n");
    assert(captured ==
           std::string("  ") + style::kGreen + "OK" + style::kReset + " prueba verificada\n");

    reset_capture();
    write_ok(nullptr);
    assert(captured ==
           std::string("  ") + style::kGreen + "OK" + style::kReset + " (sin mensaje)\n");

    // Texto con estilo discreto y casos nulos seguros.
    reset_capture();
    write_styled(style::kBoldYellow, "aviso");
    assert(captured == std::string(style::kBoldYellow) + "aviso" + style::kReset);

    reset_capture();
    write_styled(nullptr, "plano");
    assert(captured == "plano");

    reset_capture();
    write_styled(style::kCyan, nullptr);
    write_section(nullptr);
    write_subsection(nullptr);
    assert(captured.empty());

    // Con destino desactivado, ninguna función debe emitir salida.
    set_sink(nullptr);
    reset_capture();
    log(LogLevel::Info, "ignorado");
    write_section("ignorado");
    write_subsection("ignorado");
    write_ok_prefix();
    write_ok("ignorado");
    write_styled(style::kGreen, "ignorado");
    assert(captured.empty());

    return 0;
}
