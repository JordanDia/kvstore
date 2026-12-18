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
    EXPECT_EQ(bytes, "KVS1");
}

TEST(Log, AppendSetIsEighteenBytes)
{
    auto path = LogTests::FreshTempFile("kvstore_append_set.kvs");

    std::size_t expectedSize = 18;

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
    EXPECT_EQ(bytes, "KVS1" + std::string("\x01\x02\x00\x00\x00\x03\x00\x00\x00\x68\x70\x31\x30\x30", 14));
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
    EXPECT_EQ(bytes, "KVS1");
}