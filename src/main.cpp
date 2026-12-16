#include <iostream>
#include <string>
#include "Store.hpp"
#include "Command.hpp"

int main()
{
    Store store;

    std::string line;
    while (std::getline(std::cin, line))
    {
        auto commandOpt = ParseCommand(line);
        if (!commandOpt.has_value())
        {
            std::cout << "Invalid command!\n";
            continue;
        }

        Command& command = commandOpt.value();

        if (command.name == "SET")
            store.Set(command.key, command.value);
        else if (command.name == "GET")
        {
            auto value = store.Get(command.key);
            if (value.has_value())
                std::cout << "Value -> " << value.value() << '\n';
            else
                std::cout << "Key not found!\n";
        }
        else if (command.name == "DEL")
        {
            auto success = store.Delete(command.key);
            if (success)
                std::cout << "Deleted key " << command.key << '\n';
            else
                std::cout << "Key not found!\n";
        }
        else if (command.name == "EXIT")
            break;
    }
}