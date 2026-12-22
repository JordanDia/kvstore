#pragma once

#include <string>
#include <string_view>
#include <cstdint>
#include <optional>

inline constexpr std::size_t MaxKeySize = 1024;
inline constexpr std::size_t MaxValueSize = 1024 * 1024;

enum class RecordType : uint8_t { Set = 1, Delete = 2 };

struct Record
{
    RecordType Type;
    std::string Key;
    std::string Value;
};

enum class DecodeStatus { Good, CleanEnd, Damaged };
struct DecodeResult
{
    DecodeStatus Status;
    Record Data;
};

void PutU32(std::string& out, uint32_t n);
uint32_t GetU32(std::string_view bytes, std::size_t pos);

std::string EncodeRecord(const Record& record);
DecodeResult DecodeRecord(std::string_view bytes, std::size_t& pos);

uint32_t Crc32(std::string_view bytes);