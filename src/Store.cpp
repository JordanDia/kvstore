#include "Store.hpp"


Store::Store(const std::filesystem::path &path, FlushMode flushMode)
{
    ReadResult result = Log::Recover(path);
    m_DroppedBytes = result.DroppedBytes;
    m_RecoveredRecords = result.Records.size();

    for (const auto& record : result.Records)
    {
        if (record.Type == RecordType::Set)
        {
            // Set is marked nodiscard, DecodeRecord already rejected anything too big.
            (void)Set(record.Key, record.Value);
        }
        else if (record.Type == RecordType::Delete)
        {
            Delete(record.Key);
        }
    }
    
    // construct m_Log after so Set and Delete do not write to the log while rebuilding
    m_Log.emplace(path, flushMode);
}

bool Store::Set(std::string_view key, std::string_view value)
{
    if (key.size() > MaxKeySize || value.size() > MaxValueSize)
        return false;

    if (m_Log)
    {
        m_Log->Append({ RecordType::Set, std::string(key), std::string(value) });
    }

    std::string k(key);
    m_Data[k] = value;
    return true;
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

    if (m_Log)
    {
        m_Log->Append({ RecordType::Delete, std::string(key), "" });
    }

    m_Data.erase(it);

    return true;
}

std::size_t Store::Size() const
{
    return m_Data.size();
}

std::size_t Store::RecoveredRecords() const
{
    return m_RecoveredRecords;
}

std::size_t Store::DroppedBytes() const
{
    return m_DroppedBytes;
}
