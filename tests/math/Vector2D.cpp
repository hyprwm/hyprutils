#include <hyprutils/math/Vector2D.hpp>

#include <gtest/gtest.h>

using namespace Hyprutils::Math;

TEST(Math, vector2d) {
    Vector2D original(30, 40);
    Vector2D monitorSize(100, 200);

    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_NORMAL, monitorSize), Vector2D(30, 40));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_90, monitorSize), Vector2D(40, 200 - 30));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_180, monitorSize), Vector2D(100 - 30, 200 - 40));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_270, monitorSize), Vector2D(100 - 40, 30));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_FLIPPED, monitorSize), Vector2D(100 - 30, 40));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_FLIPPED_90, monitorSize), Vector2D(40, 30));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_FLIPPED_180, monitorSize), Vector2D(30, 200 - 40));
    EXPECT_EQ(original.transform(HYPRUTILS_TRANSFORM_FLIPPED_270, monitorSize), Vector2D(100 - 40, 200 - 30));
}

TEST(Math, vector2dNormalize) {
    Vector2D vec(-4, 2);
    EXPECT_EQ(vec.normalize(), 4);
    EXPECT_EQ(vec, Vector2D(-1.0, 0.5));

    Vector2D zero;
    EXPECT_EQ(zero.normalize(), 0);
    EXPECT_EQ(zero, Vector2D(0, 0));
}

TEST(Math, vector2dUnambig) {
    Vector2D vec(-4.0, 2);
    Vector2D vecOther(-4, 2);
    EXPECT_EQ(vec, vecOther);

    Vector2D vec2(2, -4.0);
    Vector2D vec2Other(2, -4);
    EXPECT_EQ(vec2, vec2Other);

    double x = 2.0;
    Vector2D vec3{x, 20};
    EXPECT_EQ(vec3, Vector2D(2, 20));
}
