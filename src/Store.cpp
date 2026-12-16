#include "Store.hpp"

void Store::Set(std::string_view key, std::string_view value)
{
    std::string k(key);
    m_data[k] = value;
}

std::optional<std::string> Store::Get(std::string_view key) const
{
    auto it = m_data.find(static_cast<std::string>(key));
    if (it == m_data.end())
        return std::nullopt;
    return it->second;
}

bool Store::Delete(std::string_view key)
{
    auto it = m_data.find(static_cast<std::string>(key));
    if (it == m_data.end())
        return false;

    m_data.erase(it);
    return true;
}

std::size_t Store::Size() const
{
    return m_data.size();
}
