#pragma once

#include "test_helpers.h"
#include "graph_project/VertexQueue.hpp"

#include <limits>
#include <utility>

TEST_CASE(VertexQueue_DefaultCtor) {
    VertexQueue queue;
    ASSERT_TRUE(queue.empty());
    ASSERT_EQ(queue.size(), 0U);
}

TEST_CASE(VertexQueue_ReservePreservesEntries) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(2));
    ASSERT_TRUE(queue.reserve(32));
    ASSERT_EQ(queue.size(), 1U);
    ASSERT_EQ(queue.tryPop(), 2U);
}

TEST_CASE(VertexQueue_ReserveTooLarge) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(2));
    assert_error(queue.reserve(std::numeric_limits<std::uint64_t>::max()), CoreError::CapacityExceeded);
    ASSERT_EQ(queue.tryPop(), 2U);
}

TEST_CASE(VertexQueue_PushSingle) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(5));
    ASSERT_FALSE(queue.empty());
    ASSERT_EQ(queue.size(), 1U);
}

TEST_CASE(VertexQueue_PopEmpty) {
    VertexQueue queue;
    ASSERT_FALSE(queue.tryPop().has_value());
}

TEST_CASE(VertexQueue_PopInInsertionOrder) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(3));
    ASSERT_TRUE(queue.push(1));
    ASSERT_TRUE(queue.push(3));
    ASSERT_EQ(queue.tryPop(), 3U);
    ASSERT_EQ(queue.tryPop(), 1U);
    ASSERT_EQ(queue.tryPop(), 3U);
    ASSERT_TRUE(queue.empty());
}

TEST_CASE(VertexQueue_PushAfterDrain) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(3));
    ASSERT_EQ(queue.tryPop(), 3U);
    ASSERT_TRUE(queue.push(9));
    ASSERT_EQ(queue.tryPop(), 9U);
}

TEST_CASE(VertexQueue_InterleavePushAndPop) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(3));
    ASSERT_TRUE(queue.push(5));
    ASSERT_EQ(queue.tryPop(), 3U);
    ASSERT_TRUE(queue.push(8));
    ASSERT_EQ(queue.tryPop(), 5U);
    ASSERT_EQ(queue.tryPop(), 8U);
}

TEST_CASE(VertexQueue_Clear) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(3));
    ASSERT_TRUE(queue.push(5));
    ASSERT_EQ(queue.tryPop(), 3U);
    queue.clear();
    ASSERT_TRUE(queue.empty());
    ASSERT_FALSE(queue.tryPop().has_value());
    ASSERT_TRUE(queue.push(8));
    ASSERT_EQ(queue.tryPop(), 8U);
}

TEST_CASE(VertexQueue_MoveConstructionAfterPop) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(3));
    ASSERT_TRUE(queue.push(5));
    ASSERT_EQ(queue.tryPop(), 3U);
    VertexQueue moved(std::move(queue));
    ASSERT_TRUE(queue.empty());
    ASSERT_EQ(moved.tryPop(), 5U);
}

TEST_CASE(VertexQueue_MoveAssignmentReplacesEntries) {
    VertexQueue original;
    VertexQueue target;
    ASSERT_TRUE(original.push(3));
    ASSERT_TRUE(original.push(5));
    ASSERT_EQ(original.tryPop(), 3U);
    ASSERT_TRUE(target.push(9));
    target = std::move(original);
    ASSERT_TRUE(original.empty());
    ASSERT_EQ(target.tryPop(), 5U);
    ASSERT_TRUE(target.empty());
}

TEST_CASE(VertexQueue_SelfMovePreservesEntries) {
    VertexQueue queue;
    ASSERT_TRUE(queue.push(8));
    VertexQueue& same = queue;
    queue = std::move(same);
    ASSERT_EQ(queue.tryPop(), 8U);
}
