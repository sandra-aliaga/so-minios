#pragma once
#include <cstddef>
#include <cstdint>
namespace minios::shell {
inline constexpr std::size_t kLineBytes = 64;
inline constexpr unsigned kMaxTokens = 5;
enum class InputEvent { Ignore, Echo, Erase, Submit, TooLong };
struct LineEditor {
    char text[kLineBytes]{};
    std::size_t length = 0;
    bool overflow = false;
    bool skip_lf = false;
    InputEvent push(std::uint8_t character);
    void reset_line();
};
enum class CommandKind {
    Empty,
    Help,
    Echo,
    Id,
    Info,
    Memory,
    Scheduler,
    Touch,
    WriteFile,
    Cat,
    List,
    Exit
};
enum class ParseError { None, UnknownCommand, InvalidArguments, TooManyArguments };
struct Command {
    CommandKind kind;
    ParseError error;
    unsigned count;
    char* tokens[kMaxTokens];
    unsigned exit_code;
};
// El buffer es escribible y tiene length+1 bytes; el editor garantiza length <= 63.
Command parse_line(char* text, std::size_t length);
} // namespace minios::shell
