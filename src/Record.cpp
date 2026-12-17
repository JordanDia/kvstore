#include "Record.hpp"
#include <type_traits>

void PutU32(std::string &out, uint32_t n)
{
    out.push_back(static_cast<char>(n & 0xFF));
    out.push_back(static_cast<char>((n >> 8) & 0xFF));
    out.push_back(static_cast<char>((n >> 16) & 0xFF));
    out.push_back(static_cast<char>((n >> 24) & 0xFF));
}

uint32_t GetU32(std::string_view bytes, std::size_t pos)
{
    uint32_t first = static_cast<unsigned char>(bytes[pos]);
    uint32_t second = static_cast<unsigned char>(bytes[pos + 1]);
    uint32_t third = static_cast<unsigned char>(bytes[pos + 2]);
    uint32_t fourth = static_cast<unsigned char>(bytes[pos + 3]);

    return (first) | (second << 8) | (third << 16) | (fourth << 24);
}

std::string EncodeRecord(const Record &record)
{
    std::string out;

    // record type
    out.push_back(static_cast<char>(record.Type));

    // sizes
    PutU32(out, record.Key.size());
    PutU32(out, record.Value.size());

    // key and value
    out.append(record.Key);
    out.append(record.Value);

    return out;
}

std::optional<Record> DecodeRecord(std::string_view bytes, std::size_t& pos)
{
    Record record;
    
    if (pos + 9 > bytes.size())
        return std::nullopt;

    uint8_t type = static_cast<uint8_t>(bytes[pos]);
    if (type != 1 && type != 2)
        return std::nullopt;
    
    record.Type = static_cast<RecordType>(type);

    uint32_t keySize = GetU32(bytes, pos + 1);
    uint32_t valueSize = GetU32(bytes, pos + 5);

    if (pos + 9 + keySize > bytes.size() || pos + 9 + keySize + valueSize > bytes.size())
        return std::nullopt;

    pos += 9;
    record.Key = bytes.substr(pos, keySize);
    pos += keySize;
    
    if (record.Type == RecordType::Set)
    {
        record.Value = bytes.substr(pos, valueSize);
        pos += valueSize;
    }

    return record;
}
