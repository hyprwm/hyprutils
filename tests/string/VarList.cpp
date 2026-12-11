#include <hyprutils/string/VarList.hpp>

#include <gtest/gtest.h>

using namespace Hyprutils::String;

TEST(String, varlist) {
    CVarList list("hello    world!", 0, 's', true);
    EXPECT_EQ(list[0], "hello");
    EXPECT_EQ(list[1], "world!");

    CVarList list2("a,,b,c", 2, ',', true);
    EXPECT_EQ(list2.size(), 2);
    EXPECT_EQ(list2[0], "a");
    EXPECT_EQ(list2[1], "b,c");

    CVarList list3("a,b", 0, ',');
    EXPECT_EQ(list3.join(" "), "a b");
    EXPECT_EQ(list3.join(" ", 0, 1), "a");
    EXPECT_EQ(list3.join(" ", 0, 1000), "a b");
}