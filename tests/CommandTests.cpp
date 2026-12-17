#include <gtest/gtest.h>
#include "Command.hpp"

TEST(ParseCommand, ExitNeedsNoKey)
{
    auto command = ParseCommand("EXIT");

    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->Name, "EXIT");
}

TEST(ParseCommand, CorrectKeyValue)
{
    auto command = ParseCommand("SET name JJ the dev");
    
    ASSERT_TRUE(command.has_value());
    EXPECT_EQ(command->Key, "name");
    EXPECT_EQ(command->Value, "JJ the dev");
}

TEST(ParseCommand, GetWithNoKeyReturnsNothing)
{
    auto command = ParseCommand("GET");
    EXPECT_FALSE(command.has_value());
}

TEST(ParseCommand, UnknownCommandReturnsNothing)
{
    auto command = ParseCommand("FOO name");
    EXPECT_FALSE(command.has_value());
}

TEST(ParseCommand, EmptyLineReturnsNothing)
{
    auto command = ParseCommand("");
    EXPECT_FALSE(command.has_value());
}