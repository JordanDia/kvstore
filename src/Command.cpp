#include <sstream>
#include "Command.hpp"

std::optional<Command> ParseCommand(std::string_view line)
{
    Command command;
    std::istringstream s{std::string(line)};
    s >> command.name >> command.key;

    if (command.name != "SET" && command.name != "GET" && command.name != "DEL" && command.name != "EXIT")
        return std::nullopt;

    if (command.name != "EXIT" && command.key.empty())
        return std::nullopt;

    std::getline(s >> std::ws, command.value, '\0');

    return command;
}