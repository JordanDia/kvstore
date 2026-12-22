#include <gtest/gtest.h>
#include <limits>
#include "Record.hpp"

TEST(Record, Put)
{
    std::string out;
    PutU32(out, 2);

    EXPECT_EQ(out, std::string("\x02\x00\x00\x00", 4));
}

TEST(Record, Get)
{
    std::string bytes = std::string("\x02\x00\x00\x00", 4);
    uint32_t n = GetU32(bytes, 0);

    EXPECT_EQ(n, 2u);

    uint32_t zero = GetU32(std::string("\x00\x00\x00\x00", 4), 0);
    EXPECT_EQ(zero, 0u);

    uint32_t one = GetU32(std::string("\x01\x00\x00\x00", 4), 0);
    EXPECT_EQ(one, 1u);

    uint32_t threeHundred = GetU32(std::string("\x2C\x01\x00\x00", 4), 0);
    EXPECT_EQ(threeHundred, 300u);
}

TEST(Record, PutThenGet)
{
    for (uint32_t n : {0u, 1u, 300u, 0x12345678u, std::numeric_limits<uint32_t>::max()})
    {
        std::string out;
        PutU32(out, n);
        EXPECT_EQ(GetU32(out, 0), n);
    }
}

TEST(Record, EncodeSet)
{
    Record record;
    record.Type = RecordType::Set;
    record.Key = "hp";
    record.Value = "100";
    
    std::string expected = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18);
    std::string result = EncodeRecord(record);

    EXPECT_EQ(result, expected);
}

TEST(Record, EncodeDelete)
{
    Record record;
    record.Type = RecordType::Delete;
    record.Key = "hp";
    
    std::string expected = std::string("\x83\x48\x3F\xCA" "\x02\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);
    std::string result = EncodeRecord(record);

    EXPECT_EQ(result, expected);
}

TEST(Record, DecodeSet)
{
    // encoded from EncodeSet test
    // SET hp 100
    std::string encoded = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18);

    std::size_t pos = 0;
    auto result = DecodeRecord(encoded, pos);

    ASSERT_EQ(result.Status, DecodeStatus::Good);

    EXPECT_EQ(result.Data.Type, RecordType::Set);
    EXPECT_EQ(result.Data.Key, "hp");
    EXPECT_EQ(result.Data.Value, "100");
}

TEST(Record, DecodeDelete)
{
    // encoded from EncodeDelete test
    // DEL hp
    std::string encoded = std::string("\x83\x48\x3F\xCA" "\x02\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);

    std::size_t pos = 0;
    auto result = DecodeRecord(encoded, pos);

    ASSERT_EQ(result.Status, DecodeStatus::Good);

    EXPECT_EQ(result.Data.Type, RecordType::Delete);
    EXPECT_EQ(result.Data.Key, "hp");
}

TEST(Record, DecodeEmptyIsCleanEnd)
{
    std::string encoded = std::string("", 0);

    std::size_t pos = 0;
    auto result = DecodeRecord(encoded, pos);

    EXPECT_EQ(result.Status, DecodeStatus::CleanEnd);
}

TEST(Record, TwoRecordsThenCutoffDeleteRecord)
{
    std::string setEncode = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18);
    std::string deleteEncode = std::string("\x83\x48\x3F\xCA" "\x02\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);
    std::string cutoffDelete = std::string("\x02\x02\x00\x00\x00", 5);

    std::string combined = setEncode + deleteEncode + cutoffDelete;

    std::size_t pos = 0;
    auto result1 = DecodeRecord(combined, pos);
    auto result2 = DecodeRecord(combined, pos);
    auto resultDeleteCutoff = DecodeRecord(combined, pos);

    ASSERT_EQ(result1.Status, DecodeStatus::Good);
    ASSERT_EQ(result2.Status, DecodeStatus::Good);

    EXPECT_EQ(result1.Data.Type, RecordType::Set);
    EXPECT_EQ(result1.Data.Key, "hp");
    EXPECT_EQ(result1.Data.Value, "100");

    EXPECT_EQ(result2.Data.Type, RecordType::Delete);
    EXPECT_EQ(result2.Data.Key, "hp");

    EXPECT_EQ(resultDeleteCutoff.Status, DecodeStatus::Damaged);

    EXPECT_EQ(pos, setEncode.size() + deleteEncode.size());
}

TEST(Record, TwoRecordsThenCutoffSetRecord)
{
    std::string setEncode = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18);
    std::string deleteEncode = std::string("\x83\x48\x3F\xCA" "\x02\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);
    std::string cutoffSet = std::string("\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30", 13);

    std::string combined = setEncode + deleteEncode + cutoffSet;

    std::size_t pos = 0;
    auto result1 = DecodeRecord(combined, pos);
    auto result2 = DecodeRecord(combined, pos);
    auto resultSetCutoff = DecodeRecord(combined, pos);

    ASSERT_EQ(result1.Status, DecodeStatus::Good);
    ASSERT_EQ(result2.Status, DecodeStatus::Good);

    EXPECT_EQ(result1.Data.Type, RecordType::Set);
    EXPECT_EQ(result1.Data.Key, "hp");
    EXPECT_EQ(result1.Data.Value, "100");

    EXPECT_EQ(result2.Data.Type, RecordType::Delete);
    EXPECT_EQ(result2.Data.Key, "hp");

    EXPECT_EQ(resultSetCutoff.Status, DecodeStatus::Damaged);

    EXPECT_EQ(pos, setEncode.size() + deleteEncode.size());
}

TEST(Record, TwoRecordsThenCleanEnd)
{
    std::string setEncode = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18);
    std::string deleteEncode = std::string("\x83\x48\x3F\xCA" "\x02\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);

    std::string combined = setEncode + deleteEncode;

    std::size_t pos = 0;
    auto result1 = DecodeRecord(combined, pos);
    auto result2 = DecodeRecord(combined, pos);
    auto cleanEnd = DecodeRecord(combined, pos);

    ASSERT_EQ(result1.Status, DecodeStatus::Good);
    ASSERT_EQ(result2.Status, DecodeStatus::Good);

    EXPECT_EQ(result1.Data.Type, RecordType::Set);
    EXPECT_EQ(result1.Data.Key, "hp");
    EXPECT_EQ(result1.Data.Value, "100");

    EXPECT_EQ(result2.Data.Type, RecordType::Delete);
    EXPECT_EQ(result2.Data.Key, "hp");

    EXPECT_EQ(cleanEnd.Status, DecodeStatus::CleanEnd);

    EXPECT_EQ(pos, setEncode.size() + deleteEncode.size());
}

TEST(Record, DecodeBadTypeIsDamaged)
{
    std::string encoded = std::string("\x43\x97\xb1\x0b" "\x03\x02\x00\x00\x00\x00\x00\x00\x00\x68\x70", 15);

    std::size_t pos = 0;
    EXPECT_EQ(DecodeRecord(encoded, pos).Status, DecodeStatus::Damaged);
    EXPECT_EQ(pos, 0);
}

TEST(Record, CrcAlgorithm)
{
    uint32_t crc = Crc32("123456789");
    EXPECT_EQ(crc, 0xCBF43926u);
}

TEST(Record, DamagedKeyOrValueIsDamaged)
{
    std::string wrongKeyCrc = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\xF8\x70\x31\x30\x30", 18);
    std::string wrongValueCrc = std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\xF1\x30\x30", 18);

    std::size_t pos = 0;
    auto result1 = DecodeRecord(wrongKeyCrc, pos);
    auto result2 = DecodeRecord(wrongValueCrc, pos);

    EXPECT_EQ(result1.Status, DecodeStatus::Damaged);
    EXPECT_EQ(result2.Status, DecodeStatus::Damaged);
    EXPECT_EQ(pos, 0);
}

TEST(Record, KeyAtLimitIsGood)
{
    std::string encoded = EncodeRecord({ RecordType::Set, std::string(MaxKeySize, 'a'), "b" });

    std::size_t pos = 0;
    EXPECT_EQ(DecodeRecord(encoded, pos).Status, DecodeStatus::Good);
    EXPECT_EQ(pos, encoded.size());
}

TEST(Record, KeyOverLimitIsDamaged)
{
    std::string encoded = EncodeRecord({ RecordType::Set, std::string(MaxKeySize + 1, 'a'), "b" });

    std::size_t pos = 0;
    EXPECT_EQ(DecodeRecord(encoded, pos).Status, DecodeStatus::Damaged);
    EXPECT_EQ(pos, 0);
}

TEST(Record, ValueAtLimitIsGood)
{
    std::string encoded = EncodeRecord({ RecordType::Set, "a", std::string(MaxValueSize, 'b') });

    std::size_t pos = 0;
    EXPECT_EQ(DecodeRecord(encoded, pos).Status, DecodeStatus::Good);
    EXPECT_EQ(pos, encoded.size());
}

TEST(Record, ValueOverLimitIsDamaged)
{
    std::string encoded = EncodeRecord({ RecordType::Set, "a", std::string(MaxValueSize + 1, 'b') });
    std::size_t pos = 0;
    EXPECT_EQ(DecodeRecord(encoded, pos).Status, DecodeStatus::Damaged);
    EXPECT_EQ(pos, 0);
}