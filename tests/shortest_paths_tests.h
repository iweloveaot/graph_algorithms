#pragma once

#include "test_helpers.h"
#include <initializer_list>
#include <limits>
#include <utility>
#include "graph_project/Bfs.hpp"
#include "graph_project/Dijkstra.hpp"

TEST_CASE(Bfs_IgnoresFractionalWeights) {
    Graph<double> graph;
    add_vertices(graph, 2);
    ASSERT_TRUE(graph.addEdge(1, 2, 2.5));
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->distanceTo(2).value(), 1U);
}

TEST_CASE(Dijkstra_RejectsNegativeWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 2);
    ASSERT_TRUE(graph.addEdge(1, 2, -1));
    assert_error(dijkstra(graph, 1), CoreError::InvalidWeight);
}

TEST_CASE(Dijkstra_RejectsUnrepresentableDistance) {
    Graph<std::uint64_t> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, unreachable - 2));
    ASSERT_TRUE(graph.addEdge(2, 3, 5));
    assert_error(dijkstra(graph, 1), CoreError::CapacityExceeded);
}

TEST_CASE(Dijkstra_IgnoresTooLargeDetourWhenShorterPathExists) {
    Graph<std::uint64_t> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, unreachable));
    ASSERT_TRUE(graph.addEdge(1, 3, 2));
    ASSERT_TRUE(graph.addEdge(3, 2, 3));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->distanceTo(2).value(), 5U);
}

void verify_path(const ShortestPathsResult& result, const Graph<Weight>& graph, VertexId target, Distance distance,
                 std::initializer_list<VertexId> vertices, std::initializer_list<EdgeId> edges) {
    ASSERT_EQ(result.distanceTo(target).value(), distance);
    const auto found = result.pathTo(target);
    ASSERT_TRUE(found);
    ASSERT_TRUE(found->has_value());
    const Path& path = **found;
    ASSERT_EQ(path.vertices.size(), vertices.size());
    ASSERT_EQ(path.edges.size(), edges.size());
    ASSERT_EQ(path.distance, distance);
    ASSERT_EQ(path.unit, result.unit());
    std::uint64_t index = 0;
    for (VertexId vertex : vertices) {
        ASSERT_EQ(path.vertices[index], vertex);
        ++index;
    }
    index = 0;
    Distance sum = 0;
    for (EdgeId id : edges) {
        ASSERT_EQ(path.edges[index], id);
        const EdgeInfo<Weight> edge = graph.edge(id).value();
        const VertexId first = path.vertices[index];
        const VertexId second = path.vertices[index + 1];
        ASSERT_TRUE((edge.first == first && edge.second == second) || (edge.second == first && edge.first == second));
        sum += static_cast<Distance>(edge.weight);
        ++index;
    }
    if (path.unit == DistanceUnit::WeightSum) {
        ASSERT_EQ(sum, distance);
    } else {
        ASSERT_EQ(path.edges.size(), distance);
    }
}

TEST_CASE(Bfs_RejectEmptyGraph) {
    Graph<Weight> graph;
    assert_error(bfs(graph, 1), CoreError::InvalidVertex);
}

TEST_CASE(Bfs_RejectMissingSource) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(bfs(graph, 0), CoreError::InvalidVertex);
    assert_error(bfs(graph, 4), CoreError::InvalidVertex);
}

TEST_CASE(Bfs_RejectDeletedSource) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    assert_error(bfs(graph, 2), CoreError::InvalidVertex);
}

TEST_CASE(Bfs_SelfPath) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->source(), 1U);
    ASSERT_EQ(result->unit(), DistanceUnit::Edges);
    verify_path(*result, graph, 1, 0, {1}, {});
}

TEST_CASE(Bfs_UnreachableTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->pathTo(2).has_value());
    ASSERT_FALSE(result->pathTo(2).value().has_value());
    ASSERT_FALSE(result->distanceTo(2).value().has_value());
}

TEST_CASE(Bfs_RejectInvalidTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    assert_error(result->distanceTo(0), CoreError::InvalidVertex);
    assert_error(result->pathTo(4), CoreError::InvalidVertex);
}

TEST_CASE(Bfs_RejectDeletedTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    assert_error(result->distanceTo(2), CoreError::InvalidVertex);
    assert_error(result->pathTo(2), CoreError::InvalidVertex);
}

TEST_CASE(Bfs_ParallelEdges) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 8));
    ASSERT_TRUE(graph.addEdge(2, 1, 3));
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 2, 1, {1, 2}, {1});
}

TEST_CASE(Bfs_WeightedTriangle) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, 10));
    ASSERT_TRUE(graph.addEdge(1, 2, 2));
    ASSERT_TRUE(graph.addEdge(2, 3, 3));
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 3, 1, {1, 3}, {1});
}

TEST_CASE(Bfs_EqualParallelCostKeepsFirstEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 1));
    ASSERT_TRUE(graph.addEdge(1, 2, 1));
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 2, 1, {1, 2}, {1});
}

TEST_CASE(Dijkstra_RejectEmptyGraph) {
    Graph<Weight> graph;
    assert_error(dijkstra(graph, 1), CoreError::InvalidVertex);
}

TEST_CASE(Dijkstra_RejectMissingSource) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(dijkstra(graph, 0), CoreError::InvalidVertex);
    assert_error(dijkstra(graph, 4), CoreError::InvalidVertex);
}

TEST_CASE(Dijkstra_RejectDeletedSource) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    assert_error(dijkstra(graph, 2), CoreError::InvalidVertex);
}

TEST_CASE(Dijkstra_SelfPath) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->source(), 1U);
    ASSERT_EQ(result->unit(), DistanceUnit::WeightSum);
    verify_path(*result, graph, 1, 0, {1}, {});
}

TEST_CASE(Dijkstra_UnreachableTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->pathTo(2).has_value());
    ASSERT_FALSE(result->pathTo(2).value().has_value());
    ASSERT_FALSE(result->distanceTo(2).value().has_value());
}

TEST_CASE(Dijkstra_RejectInvalidTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    assert_error(result->distanceTo(0), CoreError::InvalidVertex);
    assert_error(result->pathTo(4), CoreError::InvalidVertex);
}

TEST_CASE(Dijkstra_RejectDeletedTarget) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    assert_error(result->distanceTo(2), CoreError::InvalidVertex);
    assert_error(result->pathTo(2), CoreError::InvalidVertex);
}

TEST_CASE(Dijkstra_ParallelEdges) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 8));
    ASSERT_TRUE(graph.addEdge(2, 1, 3));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 2, 3, {1, 2}, {2});
}

TEST_CASE(Dijkstra_WeightedTriangle) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, 10));
    ASSERT_TRUE(graph.addEdge(1, 2, 2));
    ASSERT_TRUE(graph.addEdge(2, 3, 3));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 3, 5, {1, 2, 3}, {2, 3});
}

TEST_CASE(Dijkstra_EqualParallelCostKeepsFirstEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 1));
    ASSERT_TRUE(graph.addEdge(1, 2, 1));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 2, 1, {1, 2}, {1});
}

TEST_CASE(Dijkstra_ZeroWeightCycle) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, 0));
    ASSERT_TRUE(graph.addEdge(1, 2, 0));
    ASSERT_TRUE(graph.addEdge(2, 3, 0));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 3, 0, {1, 3}, {1});
}

TEST_CASE(Dijkstra_LargeDistance) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const Weight maxWeight = std::numeric_limits<Weight>::max();
    ASSERT_TRUE(graph.addEdge(1, 2, maxWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, maxWeight));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 3, 4294967294ULL, {1, 2, 3}, {1, 2});
}

TEST_CASE(Dijkstra_EqualDistanceExpandsLowerVertexId) {
    Graph<Weight> graph;
    add_vertices(graph, 4);
    ASSERT_TRUE(graph.addEdge(1, 3, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(3, 4, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 4, defaultWeight));
    const auto result = dijkstra(graph, 1);
    ASSERT_TRUE(result);
    verify_path(*result, graph, 4, 2, {1, 2, 4}, {2, 4});
}

TEST_CASE(ShortestPaths_AlgorithmsAgreeForUnitWeights) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, defaultWeight));
    const auto byEdges = bfs(graph, 3);
    const auto byWeight = dijkstra(graph, 3);
    ASSERT_TRUE(byEdges);
    ASSERT_TRUE(byWeight);
    for (VertexId target = 1; target <= 3; ++target) {
        ASSERT_EQ(byEdges->distanceTo(target), byWeight->distanceTo(target));
    }
}

TEST_CASE(ShortestPaths_RecomputeAfterWeightChange) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 8));
    ASSERT_TRUE(graph.addEdge(1, 2, 3));
    const auto first = dijkstra(graph, 1);
    ASSERT_TRUE(first);
    ASSERT_EQ(graph.setEdgeWeight(2, 9), true);
    const auto second = dijkstra(graph, 1);
    ASSERT_TRUE(second);
    verify_path(*second, graph, 2, 8, {1, 2}, {1});
    ASSERT_EQ(first->distanceTo(2).value(), 3U);
}

TEST_CASE(ShortestPaths_SnapshotKeepsOriginalActiveVertices) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = bfs(graph, 1);
    ASSERT_TRUE(result);
    ASSERT_TRUE(graph.removeVertex(2));
    ASSERT_EQ(graph.addVertex(), 4U);
    ASSERT_FALSE(result->distanceTo(2).value().has_value());
    assert_error(result->pathTo(4), CoreError::InvalidVertex);
}

TEST_CASE(ShortestPaths_ResultOutlivesGraph) {
    std::optional<ShortestPathsResult> result;
    {
        Graph<Weight> graph;
        add_vertices(graph, 2);
        ASSERT_TRUE(graph.addEdge(1, 2, 7));
        auto found = dijkstra(graph, 1);
        ASSERT_TRUE(found);
        result = std::move(*found);
    }
    ASSERT_EQ(result->distanceTo(2).value(), 7U);
    ASSERT_EQ(result->pathTo(2).value().value().edges[0], 1U);
}

TEST_CASE(Dijkstra_RepeatRunKeepsSameRoute) {
    Graph<Weight> graph;
    add_vertices(graph, 4);
    ASSERT_TRUE(graph.addEdge(1, 3, 0));
    ASSERT_TRUE(graph.addEdge(1, 2, 0));
    ASSERT_TRUE(graph.addEdge(3, 4, 0));
    ASSERT_TRUE(graph.addEdge(2, 4, 0));
    const auto first = dijkstra(graph, 1);
    const auto second = dijkstra(graph, 1);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    verify_path(*first, graph, 4, 0, {1, 2, 4}, {2, 4});
    verify_path(*second, graph, 4, 0, {1, 2, 4}, {2, 4});
}
