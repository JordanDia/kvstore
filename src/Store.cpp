#include "Store.hpp"

void Store::Set(std::string_view key, std::string_view value)
{
    std::string k(key);
    m_Data[k] = value;
}

std::optional<std::string> Store::Get(std::string_view key) const
{
    auto it = m_Data.find(static_cast<std::string>(key));
    if (it == m_Data.end())
        return std::nullopt;
    return it->second;
}

bool Store::Delete(std::string_view key)
{
    auto it = m_Data.find(static_cast<std::string>(key));
    if (it == m_Data.end())
        return false;

    m_Data.erase(it);
    return true;
}

std::size_t Store::Size() const
{
    return m_Data.size();
}
