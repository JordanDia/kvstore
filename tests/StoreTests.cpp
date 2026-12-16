#include <gtest/gtest.h>
#include "Store.hpp"

TEST(Store, GetMissingKeyReturnsNothing)
{
    Store store;

    EXPECT_FALSE(store.Get("coins").has_value());
    EXPECT_EQ(store.Size(), 0u);
}

TEST(Store, SetKeyTwiceKeepsSecondValue)
{
    Store store;
    
    store.Set("name", "jordan");
    store.Set("name", "jj");

    auto name = store.Get("name");
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "jj");
    EXPECT_EQ(store.Size(), 1u);
}

TEST(Store, EmptyValueDifferentFromMissingKey)
{
    Store store;

    EXPECT_FALSE(store.Get("name").has_value());
    
    store.Set("name", "");
    ASSERT_TRUE(store.Get("name").has_value());
    EXPECT_EQ(store.Get("name").value(), "");
}

TEST(Store, DeleteRemovesKey)
{
    Store store;
    store.Set("name", "jordan");
    EXPECT_TRUE(store.Delete("name"));
    EXPECT_FALSE(store.Get("name").has_value());
}

TEST(Store, DeleteMissingKeyReturnsFalse)
{
    Store store;

    EXPECT_FALSE(store.Delete("name"));
}