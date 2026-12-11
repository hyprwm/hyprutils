#include <hyprutils/string/ConstVarList.hpp>

#include <gtest/gtest.h>

using namespace Hyprutils::String;

TEST(String, constvarlist) {
    CConstVarList listConst("hello    world!", 0, 's', true);
    EXPECT_EQ(listConst[0], "hello");
    EXPECT_EQ(listConst[1], "world!");

    CConstVarList listConst2("0 set", 2, ' ');
    EXPECT_EQ(listConst2[0], "0");
    EXPECT_EQ(listConst2[1], "set");

    CConstVarList listConst3("a,b,c", 2, ',');
    EXPECT_EQ(listConst3.size(), 2);
    EXPECT_EQ(listConst3[0], "a");
    EXPECT_EQ(listConst3[1], "b,c");

    CConstVarList listConst4("a,,b,c", 2, ',', true);
    EXPECT_EQ(listConst4.size(), 2);
    EXPECT_EQ(listConst4[0], "a");
    EXPECT_EQ(listConst4[1], "b,c");

    CConstVarList listConst5("a,b", 0, ',');
    EXPECT_EQ(listConst5.join(" "), "a b");
    EXPECT_EQ(listConst5.join(" ", 0, 1), "a");
    EXPECT_EQ(listConst5.join(" ", 0, 1000), "a b");
}