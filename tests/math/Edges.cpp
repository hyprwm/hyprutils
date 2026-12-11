#include <hyprutils/math/Edges.hpp>

#include <gtest/gtest.h>

using namespace Hyprutils::Math;

TEST(Math, edgesSetters) {
    CEdges edges;
    EXPECT_EQ(edges, CEdges::NONE);

    edges.setTop(true);
    edges.setRight(true);
    EXPECT_TRUE(edges.top());
    EXPECT_TRUE(edges.right());
    EXPECT_FALSE(edges.left());
    EXPECT_FALSE(edges.bottom());

    edges.setTop(false);
    EXPECT_FALSE(edges.top());
    EXPECT_TRUE(edges.right());
}

TEST(Math, edgesOperators) {
    const CEdges topLeft = CEdges{CEdges::TOP} | CEdges{CEdges::LEFT};

    EXPECT_TRUE(topLeft.top());
    EXPECT_TRUE(topLeft.left());
    EXPECT_FALSE(topLeft.bottom());
    EXPECT_FALSE(topLeft.right());

    EXPECT_EQ(topLeft & CEdges{CEdges::LEFT}, CEdges::LEFT);
    EXPECT_EQ(topLeft ^ CEdges{CEdges::TOP}, CEdges::LEFT);

    CEdges edges = topLeft;
    edges |= CEdges::BOTTOM;
    EXPECT_TRUE(edges.bottom());

    edges &= CEdges::BOTTOM;
    EXPECT_EQ(edges, CEdges::BOTTOM);

    edges ^= CEdges::BOTTOM;
    EXPECT_EQ(edges, CEdges::NONE);
}
