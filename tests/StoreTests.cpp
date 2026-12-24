#include <gtest/gtest.h>
#include <cstdint>
#include <algorithm>
#include <fstream>
#include "Store.hpp"

namespace StoreTests {

    std::filesystem::path FreshTempFile(const std::filesystem::path& path)
    {
        auto filepath = std::filesystem::temp_directory_path() / path;
        std::filesystem::remove(filepath);
        return filepath;
    }

}

TEST(Store, GetMissingKeyReturnsNothing)
{
    Store store;

    EXPECT_FALSE(store.Get("coins").has_value());
    EXPECT_EQ(store.Size(), 0u);
}

TEST(Store, SetKeyTwiceKeepsSecondValue)
{
    Store store;
    
    EXPECT_TRUE(store.Set("name", "jordan"));
    EXPECT_TRUE(store.Set("name", "jj"));

    auto name = store.Get("name");
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "jj");
    EXPECT_EQ(store.Size(), 1u);
}

TEST(Store, EmptyValueDifferentFromMissingKey)
{
    Store store;

    EXPECT_FALSE(store.Get("name").has_value());
    
    EXPECT_TRUE(store.Set("name", ""));
    ASSERT_TRUE(store.Get("name").has_value());
    EXPECT_EQ(store.Get("name").value(), "");
}

TEST(Store, DeleteRemovesKey)
{
    Store store;
    EXPECT_TRUE(store.Set("name", "jordan"));
    EXPECT_TRUE(store.Delete("name"));
    EXPECT_FALSE(store.Get("name").has_value());
}

TEST(Store, DeleteMissingKeyReturnsFalse)
{
    Store store;

    EXPECT_FALSE(store.Delete("name"));
}

TEST(Store, RebuildKeyValueStore)
{
    auto path = StoreTests::FreshTempFile("kvstore_rebuild.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("name", "jordan"));
        EXPECT_TRUE(store.Set("hp", "100"));
        EXPECT_TRUE(store.Set("status", "rich"));
        EXPECT_TRUE(store.Set("random", "123"));
        store.Delete("random");
    }

    {
        Store store(path);
        EXPECT_EQ(store.Get("name"), "jordan");
        EXPECT_EQ(store.Get("hp"), "100");
        EXPECT_EQ(store.Get("status"), "rich");
        EXPECT_FALSE(store.Get("random"));
    }
}

TEST(Store, TwoStoresDifferentPaths)
{
    auto path1 = StoreTests::FreshTempFile("kvstore_store1.kvs");
    auto path2 = StoreTests::FreshTempFile("kvstore_store2.kvs");

    {
        Store store(path1);

        EXPECT_TRUE(store.Set("name", "jordan"));
        EXPECT_TRUE(store.Set("hp", "100"));
        EXPECT_TRUE(store.Set("status", "rich"));
    }

    {
        Store store(path2);
        EXPECT_FALSE(store.Get("name"));
        EXPECT_FALSE(store.Get("hp"));
        EXPECT_FALSE(store.Get("status"));
    }
}

TEST(Store, SpecialCharactersSurviveRestart)
{
    auto path = StoreTests::FreshTempFile("kvstore_special_characters.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("my name", "jordan dia"));
        EXPECT_TRUE(store.Set("my health", "is 100"));
        EXPECT_TRUE(store.Set("status", "very rich"));
        EXPECT_TRUE(store.Set(std::string("a\0b", 3), "abc 123"));
        EXPECT_TRUE(store.Set("newline", "line1\nline2"));
    }

    {
        Store store(path);
        EXPECT_EQ(store.Get("my name"), "jordan dia");
        EXPECT_EQ(store.Get("my health"), "is 100");
        EXPECT_EQ(store.Get("status"), "very rich");
        EXPECT_EQ(store.Get(std::string("a\0b", 3)), "abc 123");
        EXPECT_EQ(store.Get("newline"), "line1\nline2");
    }
}

TEST(Store, OpenCloseKeepsFileSize)
{
    auto path = StoreTests::FreshTempFile("kvstore_same_file_size.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("my name", "jordan dia"));
        EXPECT_TRUE(store.Set("my health", "is 100"));
        EXPECT_TRUE(store.Set("status", "very rich"));
        EXPECT_TRUE(store.Set(std::string("a\0b", 3), "abc 123"));
    }

    uintmax_t fileSize = std::filesystem::file_size(path);

    for (int i = 0; i < 5; i++)
    {
        {
            Store store(path);
        }
        uintmax_t currSize = std::filesystem::file_size(path);
        EXPECT_EQ(fileSize, currSize);
    }

}

TEST(Store, RecoverTwice)
{
    auto path = StoreTests::FreshTempFile("kvstore_recover_twice.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("name", "jordan"));
        EXPECT_TRUE(store.Set("hp", "100"));
        EXPECT_TRUE(store.Set("status", "rich"));
    }

    std::filesystem::resize_file(path, std::filesystem::file_size(path) - 5);

    {
        Store store(path);

        EXPECT_EQ(store.DroppedBytes(), 18);
        EXPECT_EQ(store.RecoveredRecords(), 2);

        EXPECT_FALSE(store.Get("status").has_value());
        EXPECT_TRUE(store.Set("hello", "there"));
    }

    {
        Store store(path);

        EXPECT_EQ(store.DroppedBytes(), 0);
        EXPECT_EQ(store.RecoveredRecords(), 3);

        EXPECT_EQ(store.Get("name"), "jordan");
        EXPECT_EQ(store.Get("hp"), "100");
        EXPECT_EQ(store.Get("hello"), "there");
    }
}

TEST(Store, KeyLimitSurvivesRestart)
{
    auto path = StoreTests::FreshTempFile("kvstore_key_limit_survives_restart.kvs");

    {
        Store store(path);
        bool success = store.Set(std::string(MaxKeySize, 'a'), "b");
        EXPECT_TRUE(success);
    }

    {
        Store store(path);
        auto value = store.Get(std::string(MaxKeySize, 'a'));
        
        ASSERT_TRUE(value.has_value());
        EXPECT_EQ(*value, "b");
    }
}

TEST(Store, ValueLimitSurvivesRestart)
{
    auto path = StoreTests::FreshTempFile("kvstore_value_limit_survives_restart.kvs");

    {
        Store store(path);
        bool success = store.Set("a", std::string(MaxValueSize, 'b'));
        EXPECT_TRUE(success);
    }

    {
        Store store(path);
        auto value = store.Get("a");
        
        ASSERT_TRUE(value.has_value());
        EXPECT_EQ(*value, std::string(MaxValueSize, 'b'));
    }
}

TEST(Store, OverLimitIsRejected)
{
    auto path = StoreTests::FreshTempFile("kvstore_key_over_limit_rejected.kvs");

    {
        Store store(path);
        EXPECT_TRUE(store.Set("name", "jordan"));
    }

    uintmax_t originalFileSize = std::filesystem::file_size(path);

    {
        Store store(path);
        EXPECT_FALSE(store.Set(std::string(MaxKeySize + 1, 'a'), "b"));
        EXPECT_FALSE(store.Set("a", std::string(MaxValueSize + 1, 'b')));

        EXPECT_FALSE(store.Get(std::string(MaxKeySize + 1, 'a')).has_value());
        EXPECT_FALSE(store.Get("a").has_value());
    }

    EXPECT_EQ(originalFileSize, std::filesystem::file_size(path));
}

TEST(Store, OverLimitMemoryOnlyStore)
{
    {
        Store store;
        EXPECT_FALSE(store.Set(std::string(MaxKeySize + 1, 'a'), "b"));
        EXPECT_FALSE(store.Set("a", std::string(MaxValueSize + 1, 'b')));
        EXPECT_EQ(store.Size(), 0);
    }
}

TEST(Store, NeverModeWritesBeforeClose)
{
    auto path = StoreTests::FreshTempFile("kvstore_never_mode_writes_before_close.kvs");

    {
        Store store(path, FlushMode::Never);
        EXPECT_TRUE(store.Set("name", "jordan"));

        ReadResult result = Log::Recover(path);

        ASSERT_EQ(result.Records.size(), 1);
        EXPECT_EQ(result.DroppedBytes, 0);

        EXPECT_EQ(result.Records[0].Key, "name");
        EXPECT_EQ(result.Records[0].Value, "jordan");
    }
}

TEST(Store, AlwaysModeWritesBeforeClose)
{
    auto path = StoreTests::FreshTempFile("kvstore_always_mode_writes_before_close.kvs");

    {
        Store store(path);
        EXPECT_TRUE(store.Set("name", "jordan"));

        ReadResult result = Log::Recover(path);

        ASSERT_EQ(result.Records.size(), 1);
        EXPECT_EQ(result.DroppedBytes, 0);

        EXPECT_EQ(result.Records[0].Key, "name");
        EXPECT_EQ(result.Records[0].Value, "jordan");
    }
}

TEST(Store, CutAtAnyLength)
{
    auto path = StoreTests::FreshTempFile("kvstore_cut_any_length.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("a", "b"));
        EXPECT_TRUE(store.Set("c", "d"));
        EXPECT_TRUE(store.Set("e", "f"));
    }

    std::ifstream in(path, std::ios::binary);
    std::string bytes = std::string(std::istreambuf_iterator<char>(in), {});
    in.close();

    std::vector<std::pair<std::string, std::string>> v;
    v.push_back({ "a", "b" });
    v.push_back({ "c", "d" });
    v.push_back({ "e", "f" });

    constexpr std::size_t length = 49;

    ASSERT_EQ(bytes.size(), length);

    for (std::size_t cutSize = 0; cutSize <= length; cutSize++)
    {
        SCOPED_TRACE("cut to " + std::to_string(cutSize) + " bytes");

        auto cutPath = StoreTests::FreshTempFile("kvstore_cut_path.kvs");
        {
            std::ofstream out(cutPath, std::ios::binary);
            out.write(bytes.data(), cutSize);
        }

        ReadResult result = Log::Recover(cutPath);
        std::size_t expectedRecordCount = cutSize < 4 ? 0 : (cutSize - 4) / 15;

        ASSERT_EQ(result.Records.size(), expectedRecordCount);

        for (std::size_t r = 0; r < expectedRecordCount; r++)
        {
            EXPECT_EQ(result.Records[r].Key, v[r].first);
            EXPECT_EQ(result.Records[r].Value, v[r].second);
        }

        std::size_t expectedKept = cutSize < 4 ? 0 : expectedRecordCount * 15 + 4;
        std::size_t expectedDropped = cutSize - expectedKept;

        EXPECT_EQ(result.GoodBytes, expectedKept);
        EXPECT_EQ(result.DroppedBytes, expectedDropped);
        EXPECT_EQ(std::filesystem::file_size(cutPath), expectedKept);
    }
}

TEST(Store, FlipAnyByte)
{
    auto path = StoreTests::FreshTempFile("kvstore_flip_any_byte.kvs");

    {
        Store store(path);

        EXPECT_TRUE(store.Set("a", "b"));
        EXPECT_TRUE(store.Set("c", "d"));
        EXPECT_TRUE(store.Set("e", "f"));
    }

    std::ifstream in(path, std::ios::binary);
    std::string bytes = std::string(std::istreambuf_iterator<char>(in), {});
    in.close();

    std::vector<std::pair<std::string, std::string>> v;
    v.push_back({ "a", "b" });
    v.push_back({ "c", "d" });
    v.push_back({ "e", "f" });

    constexpr std::size_t length = 49;

    ASSERT_EQ(bytes.size(), length);

    for (std::size_t flipPos = 0; flipPos < bytes.size(); flipPos++)
    {
        SCOPED_TRACE("flipped byte " + std::to_string(flipPos));

        std::string damaged = bytes;
        damaged[flipPos] ^= 0xFF;

        auto damagedPath = StoreTests::FreshTempFile("kvstore_damaged_path.kvs");
        {
            std::ofstream out(damagedPath, std::ios::binary);
            out.write(damaged.data(), damaged.size());
        }

        if (flipPos < 4)
        {
            EXPECT_THROW(Log::Recover(damagedPath), std::runtime_error);
            ASSERT_EQ(std::filesystem::file_size(damagedPath), static_cast<uintmax_t>(49));
            continue;
        }

        ReadResult result = Log::Recover(damagedPath);
        std::size_t expectedRecordCount = (flipPos - 4) / 15;

        ASSERT_EQ(result.Records.size(), expectedRecordCount);

        for (std::size_t r = 0; r < expectedRecordCount; r++)
        {
            EXPECT_EQ(result.Records[r].Key, v[r].first);
            EXPECT_EQ(result.Records[r].Value, v[r].second);
        }

        std::size_t expectedKept = expectedRecordCount * 15 + 4;
        std::size_t expectedDropped = length - expectedKept;

        EXPECT_EQ(result.GoodBytes, expectedKept);
        EXPECT_EQ(result.DroppedBytes, expectedDropped);
        EXPECT_EQ(std::filesystem::file_size(damagedPath), expectedKept);



    }
}