#include "../../user/shell/input.hpp"
#include <cassert>
#include <cstring>
using namespace minios::shell;
namespace {
Command parse(const char* input, char (&buffer)[kLineBytes]) {
    const auto length = std::strlen(input);
    assert(length < kLineBytes);
    std::memcpy(buffer, input, length + 1);
    return parse_line(buffer, length);
}
} // namespace
int main() {
    char buffer[kLineBytes];
    assert(parse("  \t ", buffer).kind == CommandKind::Empty);
    assert(parse("help", buffer).kind == CommandKind::Help);
    assert(parse("id", buffer).kind == CommandKind::Id);
    assert(parse("info", buffer).kind == CommandKind::Info);
    assert(parse("mem", buffer).kind == CommandKind::Memory);
    assert(parse("sched", buffer).kind == CommandKind::Scheduler);
    assert(parse("touch /a", buffer).kind == CommandKind::Touch);
    assert(parse("cat /a", buffer).kind == CommandKind::Cat);
    assert(parse("ls", buffer).kind == CommandKind::List);
    assert(parse("write /a hola mundo", buffer).kind == CommandKind::WriteFile);
    assert(parse("write /a", buffer).error == ParseError::None);
    assert(parse("touch", buffer).error == ParseError::InvalidArguments);
    assert(parse("touch /a /b", buffer).error == ParseError::InvalidArguments);
    assert(parse("cat", buffer).error == ParseError::InvalidArguments);
    assert(parse("ls /a", buffer).error == ParseError::InvalidArguments);
    assert(parse("write", buffer).error == ParseError::InvalidArguments);
    auto command = parse("echo  uno\tdos tres cuatro", buffer);
    assert(command.error == ParseError::None && command.count == 5);
    assert(std::strcmp(command.tokens[1], "uno") == 0 &&
           std::strcmp(command.tokens[4], "cuatro") == 0);
    assert(parse("echo", buffer).error == ParseError::None);
    assert(parse("echo a b c d e", buffer).error == ParseError::TooManyArguments);
    assert(parse("help x", buffer).error == ParseError::InvalidArguments);
    assert(parse("id 1", buffer).error == ParseError::InvalidArguments);
    assert(parse("desconocido", buffer).error == ParseError::UnknownCommand);
    assert(parse("exit", buffer).exit_code == 0);
    assert(parse("exit 255", buffer).exit_code == 255);
    assert(parse("exit 256", buffer).error == ParseError::InvalidArguments);
    assert(parse("exit -1", buffer).error == ParseError::InvalidArguments);
    assert(parse("exit 99999999999999999999999999", buffer).error == ParseError::InvalidArguments);
    assert(parse("exit 1 extra", buffer).error == ParseError::InvalidArguments);
    assert(parse_line(nullptr, 0).error == ParseError::InvalidArguments);
    assert(parse_line(buffer, kLineBytes).error == ParseError::InvalidArguments);
    LineEditor editor{};
    assert(editor.push(8) == InputEvent::Ignore);
    for (auto character : "echo hola") {
        if (character != 0) {
            assert(editor.push(character) == InputEvent::Echo);
        }
    }
    assert(editor.push(127) == InputEvent::Erase);
    assert(editor.push('a') == InputEvent::Echo);
    assert(editor.push('\r') == InputEvent::Submit);
    command = parse_line(editor.text, editor.length);
    assert(command.kind == CommandKind::Echo && std::strcmp(command.tokens[1], "hola") == 0);
    editor.reset_line();
    assert(editor.push('\n') == InputEvent::Ignore && editor.length == 0);
    assert(editor.push(0) == InputEvent::Ignore);
    assert(editor.push(255) == InputEvent::Ignore);
    assert(editor.push('\t') == InputEvent::Echo && editor.text[0] == ' ');
    editor.reset_line();
    for (unsigned i = 0; i < kLineBytes - 1; ++i) {
        assert(editor.push('x') == InputEvent::Echo);
    }
    assert(editor.length == 63 && editor.text[63] == '\0');
    assert(editor.push('x') == InputEvent::Ignore && editor.overflow);
    assert(editor.push(8) == InputEvent::Ignore);
    assert(editor.push('\n') == InputEvent::TooLong);
    editor.reset_line();
    assert(editor.push('i') == InputEvent::Echo && editor.push('d') == InputEvent::Echo);
    assert(editor.push('\n') == InputEvent::Submit);
    assert(parse_line(editor.text, editor.length).kind == CommandKind::Id);
}
