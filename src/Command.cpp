#include <sstream>
#include "Command.hpp"

std::optional<Command> ParseCommand(std::string_view line)
{
    Command command;
    std::istringstream s{std::string(line)};
    s >> command.Name >> command.Key;

    if (command.Name != "SET" && command.Name != "GET" && command.Name != "DEL" && command.Name != "EXIT")
        return std::nullopt;

    if (command.Name != "EXIT" && command.Key.empty())
        return std::nullopt;

    std::getline(s >> std::ws, command.Value, '\0');

    return command;
}