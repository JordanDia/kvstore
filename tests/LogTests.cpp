#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include "Log.hpp"
#include "Store.hpp"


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

TEST(Log, Recover)
{
    auto path = LogTests::FreshTempFile("kvstore_recover.kvs");

    {
        Record set1 = { RecordType::Set, "hp", "100" };
        Record set2 = { RecordType::Set, "hp", "50" };
        Record del1 = { RecordType::Delete, "hp", ""};

        Log log(path);
        log.Append(set1);
        log.Append(set2);
        log.Append(del1);
    }

    ReadResult result = Log::Recover(path);
    auto records = result.Records;

    ASSERT_EQ(records.size(), 3u);

    EXPECT_EQ(records[0].Type, RecordType::Set);
    EXPECT_EQ(records[0].Key, "hp");
    EXPECT_EQ(records[0].Value, "100");

    EXPECT_EQ(records[1].Type, RecordType::Set);
    EXPECT_EQ(records[1].Key, "hp");
    EXPECT_EQ(records[1].Value, "50");

    EXPECT_EQ(records[2].Type, RecordType::Delete);
    EXPECT_EQ(records[2].Key, "hp");

    EXPECT_EQ(result.GoodBytes, std::filesystem::file_size(path));
    EXPECT_EQ(result.DroppedBytes, 0);
}

TEST(Log, MissingFileGivesNoRecords)
{
    auto path = LogTests::FreshTempFile("kvstore_missing_file.kvs");

    ReadResult result = Log::Recover(path);
    EXPECT_EQ(result.Records.size(), 0);
    EXPECT_EQ(result.GoodBytes, 0);
    EXPECT_FALSE(std::filesystem::exists(path));
    EXPECT_EQ(result.DroppedBytes, 0);
}

TEST(Log, LeftoverByteGetsRemovedOnRecover)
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

    std::size_t originalSize = std::filesystem::file_size(path);

    ASSERT_TRUE(file.is_open());
    file.put('\0');
    file.close();

    ReadResult result = Log::Recover(path);

    EXPECT_EQ(result.GoodBytes, std::filesystem::file_size(path));
    EXPECT_EQ(result.DroppedBytes, 1);
    EXPECT_EQ(originalSize, std::filesystem::file_size(path));
    EXPECT_EQ(result.Records.size(), 3);
}


TEST(Log, WrongHeaderThrows)
{
    auto path = LogTests::FreshTempFile("kvstore_wrong_header.kvs");

    std::ofstream file(path, std::ios::binary);

    ASSERT_TRUE(file.is_open());
    file << "ABCD";
    file.close();

    EXPECT_THROW(Log::Recover(path), std::runtime_error);
    
    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes, "ABCD");
}

TEST(Log, CutoffHeaderReturnsEmptyFile)
{
    auto path = LogTests::FreshTempFile("kvstore_cutoff_header.kvs");

    std::ofstream file(path, std::ios::binary);

    ASSERT_TRUE(file.is_open());
    file << "KV";
    file.close();

    ReadResult result = Log::Recover(path);

    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes, "");

    {
        Store store(path);
    }

    bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes, std::string(Log::Header));
    EXPECT_TRUE(result.Records.empty());
    EXPECT_EQ(result.GoodBytes, 0);
    EXPECT_EQ(result.DroppedBytes, 2);
}

TEST(Log, FileIsNotOurs)
{
    auto path = LogTests::FreshTempFile("kvstore_file_is_not_ours.kvs");

    std::ofstream file(path, std::ios::binary);

    ASSERT_TRUE(file.is_open());
    file << "KX";
    file.close();

    EXPECT_THROW(Log::Recover(path), std::runtime_error);

    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes, "KX");
}

TEST(Log, EmptyFileRecoverGivesZeroRecordsZeroGoodBytes)
{
    auto path = LogTests::FreshTempFile("kvstore_empty_file_recover.kvs");

    std::ofstream file(path, std::ios::binary);
    file.close();

    ReadResult result = Log::Recover(path);

    EXPECT_TRUE(result.Records.empty());
    EXPECT_EQ(result.GoodBytes, 0);
    
    std::string bytes = LogTests::ReadFile(path);
    EXPECT_EQ(bytes, "");

    {
        Store store(path);
        EXPECT_TRUE(store.Set("hp", "100"));
    }

    {
        Store store(path);
        EXPECT_EQ(store.Get("hp"), "100");
    }
}

