#include <iostream>
#include <string>
#include "Store.hpp"
#include "Command.hpp"

int main()
{
    Store store("data.kvs");

    std::cout << "Recovered " << store.RecoveredRecords() << " records, dropped " << store.DroppedBytes() << " damaged bytes.\n";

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

        if (command.Name == "SET")
        {
            bool result = store.Set(command.Key, command.Value);

            if (!result)
            {
                std::cout << "Key or value is too long!\n";
            }
        }
        else if (command.Name == "GET")
        {
            auto value = store.Get(command.Key);
            if (value.has_value())
                std::cout << "Value -> " << value.value() << '\n';
            else
                std::cout << "Key not found!\n";
        }
        else if (command.Name == "DEL")
        {
            auto success = store.Delete(command.Key);
            if (success)
                std::cout << "Deleted key " << command.Key << '\n';
            else
                std::cout << "Key not found!\n";
        }
        else if (command.Name == "EXIT")
            break;
    }
}