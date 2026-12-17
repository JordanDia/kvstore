#pragma once

#include <unordered_map>
#include <string>
#include <optional>
#include <string_view>


class Store
{
public:
    void Set(std::string_view key, std::string_view value);
    std::optional<std::string> Get(std::string_view key) const;
    bool Delete(std::string_view key);
    std::size_t Size() const;

private:
    std::unordered_map<std::string, std::string> m_Data;

};