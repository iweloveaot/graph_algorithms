#pragma once

#include "test_helpers.h"
#include "graph_project/detail/DijkstraFrontier.hpp"

FrontierKey pop_key(DijkstraFrontier& frontier) {
    const auto popped = frontier.tryPopMin();
    ASSERT_TRUE(popped);
    ASSERT_TRUE(popped->has_value());
    return **popped;
}

TEST_CASE(DijkstraFrontier_Empty) {
    DijkstraFrontier frontier;
    ASSERT_TRUE(frontier.empty());
}

TEST_CASE(DijkstraFrontier_PopEmpty) {
    DijkstraFrontier frontier;
    const auto popped = frontier.tryPopMin();
    ASSERT_TRUE(popped);
    ASSERT_FALSE(popped->has_value());
}

TEST_CASE(DijkstraFrontier_PopMinimumDistance) {
    DijkstraFrontier frontier;
    frontier.insert({8, 1});
    frontier.insert({3, 7});
    ASSERT_EQ(pop_key(frontier).vertex, 7U);
    ASSERT_EQ(pop_key(frontier).vertex, 1U);
    ASSERT_TRUE(frontier.empty());
}

TEST_CASE(DijkstraFrontier_EqualDistancesUseVertexId) {
    DijkstraFrontier frontier;
    frontier.insert({3, 7});
    frontier.insert({3, 1});
    ASSERT_EQ(pop_key(frontier).vertex, 1U);
    ASSERT_EQ(pop_key(frontier).vertex, 7U);
}

TEST_CASE(DijkstraFrontier_ReplaceRemovesOldKey) {
    DijkstraFrontier frontier;
    frontier.insert({8, 1});
    frontier.insert({5, 2});
    ASSERT_TRUE(frontier.replace({8, 1}, {3, 1}));
    ASSERT_EQ(pop_key(frontier).distance, 3U);
    ASSERT_EQ(pop_key(frontier).distance, 5U);
    ASSERT_TRUE(frontier.empty());
}

TEST_CASE(DijkstraFrontier_ReplaceMissingKey) {
    DijkstraFrontier frontier;
    assert_error(frontier.replace({8, 1}, {3, 1}), CoreError::InvalidFrontier);
}

TEST_CASE(DijkstraFrontier_ReplaceRejectsDifferentVertex) {
    DijkstraFrontier frontier;
    frontier.insert({8, 1});
    assert_error(frontier.replace({8, 1}, {3, 2}), CoreError::InvalidFrontier);
    ASSERT_EQ(pop_key(frontier).vertex, 1U);
}

TEST_CASE(DijkstraFrontier_ReplaceRejectsEqualPriority) {
    DijkstraFrontier frontier;
    frontier.insert({8, 1});
    assert_error(frontier.replace({8, 1}, {8, 1}), CoreError::InvalidFrontier);
    ASSERT_EQ(pop_key(frontier).distance, 8U);
}

TEST_CASE(DijkstraFrontier_ReplaceRejectsHigherPriorityValue) {
    DijkstraFrontier frontier;
    frontier.insert({8, 1});
    assert_error(frontier.replace({8, 1}, {9, 1}), CoreError::InvalidFrontier);
    ASSERT_EQ(pop_key(frontier).distance, 8U);
}

TEST_CASE(FrontierKey_Irreflexive) {
    const FrontierKey key{4, 2};
    ASSERT_FALSE(key < key);
}
