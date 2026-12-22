#pragma once

#include <unordered_map>
#include <string>
#include <filesystem>
#include <optional>
#include <string_view>
#include "Log.hpp"

class Store
{
public:

    Store() = default;
    explicit Store(const std::filesystem::path& path, FlushMode flushMode = FlushMode::Always);

    [[nodiscard]] bool Set(std::string_view key, std::string_view value);
    std::optional<std::string> Get(std::string_view key) const;
    bool Delete(std::string_view key);
    std::size_t Size() const;

    std::size_t RecoveredRecords() const;
    std::size_t DroppedBytes() const;

private:
    std::unordered_map<std::string, std::string> m_Data;
    std::optional<Log> m_Log;

    std::size_t m_RecoveredRecords = 0;
    std::size_t m_DroppedBytes = 0;
};