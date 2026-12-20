#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include "Log.hpp"


namespace LogTests {

    std::string ReadFile(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), {});
    }
    
    std::filesystem::path FreshTempFile(const std::filesystem::path& path)
    {
        auto filepath = std::filesystem::temp_directory_path() / path;
        std::filesystem::remove(filepath);
        return filepath;
    }

}

TEST(Log, NewFileIsFourBytes)
{
    auto path = LogTests::FreshTempFile("kvstore_new_file.kvs");

    std::size_t expectedSize = 4;

    {
        Log log(path);
    }

    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes.size(), expectedSize);
    EXPECT_EQ(bytes, "KVS2");
}

TEST(Log, AppendSetIsTwentyTwoBytes)
{
    auto path = LogTests::FreshTempFile("kvstore_append_set.kvs");

    std::size_t expectedSize = 22;

    {
        Log log(path);

        Record record;
        record.Type = RecordType::Set;
        record.Key = "hp";
        record.Value = "100";

        log.Append(record);
    }

    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes.size(), expectedSize);
    EXPECT_EQ(bytes, std::string(Log::Header) + std::string("\xD7\x04\x2E\x0B" "\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 18));
}

TEST(Log, OpenSameFileTwiceIsFourBytes)
{
    auto path = LogTests::FreshTempFile("kvstore_open_twice.kvs");

    std::size_t expectedSize = 4;

    {
        Log log(path);
    }

    {
        Log log(path);
    }

    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes.size(), expectedSize);
    EXPECT_EQ(bytes, std::string(Log::Header));
}

TEST(Log, ReadAll)
{
    auto path = LogTests::FreshTempFile("kvstore_read_all.kvs");

    {
        Record set1 = { RecordType::Set, "hp", "100" };
        Record set2 = { RecordType::Set, "hp", "50" };
        Record del1 = { RecordType::Delete, "hp", ""};

        Log log(path);
        log.Append(set1);
        log.Append(set2);
        log.Append(del1);
    }

    std::vector<Record> records = Log::ReadAll(path);

    ASSERT_EQ(records.size(), 3u);

    EXPECT_EQ(records[0].Type, RecordType::Set);
    EXPECT_EQ(records[0].Key, "hp");
    EXPECT_EQ(records[0].Value, "100");

    EXPECT_EQ(records[1].Type, RecordType::Set);
    EXPECT_EQ(records[1].Key, "hp");
    EXPECT_EQ(records[1].Value, "50");

    EXPECT_EQ(records[2].Type, RecordType::Delete);
    EXPECT_EQ(records[2].Key, "hp");
}

TEST(Log, MissingFileGivesNoRecords)
{
    auto path = LogTests::FreshTempFile("kvstore_missing_file.kvs");

    std::vector<Record> records = Log::ReadAll(path);
    EXPECT_EQ(records.size(), 0);
}

TEST(Log, LeftoverByteThrows)
{
    auto path = LogTests::FreshTempFile("kvstore_left_over_byte.kvs");

    {
        Record set1 = { RecordType::Set, "hp", "100" };
        Record set2 = { RecordType::Set, "hp", "50" };
        Record del1 = { RecordType::Delete, "hp", ""};

        Log log(path);
        log.Append(set1);
        log.Append(set2);
        log.Append(del1);
    }

    std::ofstream file(path, std::ios::binary | std::ios::app);

    ASSERT_TRUE(file.is_open());
    file.put('\0');
    file.close();

    EXPECT_THROW(Log::ReadAll(path), std::runtime_error);
}

TEST(Log, WrongHeaderThrows)
{
    auto path = LogTests::FreshTempFile("kvstore_wrong_header.kvs");

    std::ofstream file(path, std::ios::binary);

    ASSERT_TRUE(file.is_open());
    file << "ABCD";
    file.close();

    EXPECT_THROW(Log::ReadAll(path), std::runtime_error);
}