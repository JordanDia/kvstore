#pragma once

#include <string>
#include <string_view>
#include <optional>

struct Command
{
    std::string Name;
    std::string Key;
    std::string Value;
};

std::optional<Command> ParseCommand(std::string_view line);