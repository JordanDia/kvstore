#pragma once

#include <string>
#include <string_view>
#include <optional>

struct Command
{
    std::string name;
    std::string key;
    std::string value;
};

std::optional<Command> ParseCommand(std::string_view line);