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
    std::string body;

    // record type
    body.push_back(static_cast<char>(record.Type));

    // sizes
    PutU32(body, record.Key.size());
    PutU32(body, record.Value.size());

    // key and value
    body.append(record.Key);
    body.append(record.Value);

    // crc
    uint32_t crc = Crc32(body);
    std::string crcByteString;
    PutU32(crcByteString, crc);
    
    // combine
    out.append(crcByteString);
    out.append(body);

    return out;
}

DecodeResult DecodeRecord(std::string_view bytes, std::size_t& pos)
{
    if (pos == bytes.size())
        return { DecodeStatus::CleanEnd, {} };

    Record record{};
    
    if (pos + 13 > bytes.size())
        return { DecodeStatus::Damaged, {} };

    std::size_t currPos = pos;
    currPos += 4;

    uint8_t type = static_cast<uint8_t>(bytes[currPos]);
    
    record.Type = static_cast<RecordType>(type);

    uint32_t keySize = GetU32(bytes, currPos + 1);
    uint32_t valueSize = GetU32(bytes, currPos + 5);

    if (keySize > MaxKeySize || valueSize > MaxValueSize)
        return { DecodeStatus::Damaged, {} }; 

    if (currPos + 9 + keySize + valueSize > bytes.size())
        return { DecodeStatus::Damaged, {} };

    currPos += 9;
    record.Key = bytes.substr(currPos, keySize);
    currPos += keySize;
    
    if (record.Type == RecordType::Set)
    {
        record.Value = bytes.substr(currPos, valueSize);
    }
    currPos += valueSize;
    
    uint32_t crc = GetU32(bytes, pos);
    uint32_t newCrc = Crc32(bytes.substr(pos + 4, currPos - (pos + 4)));

    if (crc != newCrc)
        return { DecodeStatus::Damaged, {} };

    // check type after crc is valid
    if (type != 1 && type != 2)
        return { DecodeStatus::Damaged, {} };

    pos = currPos;
    
    return { DecodeStatus::Good, record };
}

uint32_t Crc32(std::string_view bytes)
{

    uint32_t crc = 0xFFFFFFFF;
    for (unsigned char byte : bytes)
    {
        crc ^= byte;
        for (int bit = 0; bit < 8; bit++)
        {
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
        }
    }
    return ~crc;
}
