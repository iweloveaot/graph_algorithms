#pragma once

#include "test_helpers.h"
#include <set>
#include <utility>
#include "graph_project/Coloring.hpp"

TEST_CASE(Coloring_IgnoresTextWeights) {
    Graph<std::string> graph;
    add_vertices(graph, 2);
    ASSERT_TRUE(graph.addEdge(1, 2, "north"));
    const auto result = colorGraph(graph, ColoringMethod::Dsatur);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->colorCount, 2U);
}

struct CheckVertexColor {
    const ColoringResult& result;
    std::set<ColorId>& colors;
    void operator()(VertexId vertex) const {
        const auto color = result.colorOf(vertex);
        ASSERT_TRUE(color);
        ASSERT_TRUE(*color != noColor);
        colors.insert(*color);
    }
};

struct CheckNeighborColors {
    const ColoringResult& result;
    void operator()(const EdgeInfo<Weight>& edge) const {
        ASSERT_TRUE(result.colorOf(edge.first) != result.colorOf(edge.second));
    }
};

ColoringResult color_graph(const Graph<Weight>& graph, ColoringMethod method) {
    auto result = colorGraph(graph, method);
    ASSERT_TRUE(result);
    ASSERT_EQ(result->colors.size(), graph.vertexSlotCount());
    std::set<ColorId> used;
    graph.forEachVertex(CheckVertexColor{*result, used});
    graph.forEachEdge(CheckNeighborColors{*result});
    ASSERT_EQ(result->colorCount, used.size());
    return std::move(*result);
}

void make_coloring_cycle(Graph<Weight>& graph) {
    add_vertices(graph, 6);
    ASSERT_TRUE(graph.addEdge(1, 4, defaultWeight));
    ASSERT_TRUE(graph.addEdge(4, 5, defaultWeight));
    ASSERT_TRUE(graph.addEdge(5, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, defaultWeight));
    ASSERT_TRUE(graph.addEdge(3, 6, defaultWeight));
    ASSERT_TRUE(graph.addEdge(6, 1, defaultWeight));
}

TEST_CASE(Coloring_FirstFitById_Empty) {
    Graph<Weight> graph;
    const auto result = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_EQ(result.colorCount, 0U);
}

TEST_CASE(Coloring_FirstFitById_IsolatedVertices) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_EQ(result.colorCount, 1U);
    ASSERT_EQ(result.colorOf(3), 1U);
}

TEST_CASE(Coloring_FirstFitById_Cycle) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto result = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_EQ(result.colorCount, 3U);
}

TEST_CASE(Coloring_FirstFitById_ParallelEdgesDoNotChangeColors) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto before = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_TRUE(graph.addEdge(1, 4, 9));
    ASSERT_TRUE(graph.addEdge(4, 1, 0));
    const auto after = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_EQ(before.colorCount, after.colorCount);
    for (VertexId id = 1; id <= 6; ++id) {
        ASSERT_EQ(before.colorOf(id), after.colorOf(id));
    }
}

TEST_CASE(Coloring_FirstFitByDegree_Empty) {
    Graph<Weight> graph;
    const auto result = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_EQ(result.colorCount, 0U);
}

TEST_CASE(Coloring_FirstFitByDegree_IsolatedVertices) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_EQ(result.colorCount, 1U);
    ASSERT_EQ(result.colorOf(3), 1U);
}

TEST_CASE(Coloring_FirstFitByDegree_Cycle) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto result = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_EQ(result.colorCount, 3U);
}

TEST_CASE(Coloring_FirstFitByDegree_ParallelEdgesDoNotChangeColors) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto before = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_TRUE(graph.addEdge(1, 4, 9));
    ASSERT_TRUE(graph.addEdge(4, 1, 0));
    const auto after = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_EQ(before.colorCount, after.colorCount);
    for (VertexId id = 1; id <= 6; ++id) {
        ASSERT_EQ(before.colorOf(id), after.colorOf(id));
    }
}

TEST_CASE(Coloring_Dsatur_Empty) {
    Graph<Weight> graph;
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_EQ(result.colorCount, 0U);
}

TEST_CASE(Coloring_Dsatur_IsolatedVertices) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_EQ(result.colorCount, 1U);
    ASSERT_EQ(result.colorOf(3), 1U);
}

TEST_CASE(Coloring_Dsatur_Cycle) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_EQ(result.colorCount, 2U);
}

TEST_CASE(Coloring_Dsatur_ParallelEdgesDoNotChangeColors) {
    Graph<Weight> graph;
    make_coloring_cycle(graph);
    const auto before = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_TRUE(graph.addEdge(1, 4, 9));
    ASSERT_TRUE(graph.addEdge(4, 1, 0));
    const auto after = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_EQ(before.colorCount, after.colorCount);
    for (VertexId id = 1; id <= 6; ++id) {
        ASSERT_EQ(before.colorOf(id), after.colorOf(id));
    }
}

TEST_CASE(Coloring_RejectUnknownMethod) {
    Graph<Weight> graph;
    assert_error(colorGraph(graph, static_cast<ColoringMethod>(99)), CoreError::InvalidColoringMethod);
}

TEST_CASE(Coloring_DeletedVertexHasNoColor) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_FALSE(result.colorOf(2).has_value());
    ASSERT_EQ(result.colorOf(3), 1U);
}

TEST_CASE(Coloring_OutOfRangeVertexHasNoColor) {
    Graph<Weight> graph;
    add_vertices(graph, 1);
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_FALSE(result.colorOf(noVertex).has_value());
    ASSERT_FALSE(result.colorOf(2).has_value());
}

TEST_CASE(Coloring_DisconnectedComponentsReuseColors) {
    Graph<Weight> graph;
    add_vertices(graph, 4);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(3, 4, defaultWeight));
    const auto result = color_graph(graph, ColoringMethod::FirstFitById);
    ASSERT_EQ(result.colorCount, 2U);
}

TEST_CASE(Coloring_DegreeOrderPicksCenterFirst) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, defaultWeight));
    const auto result = color_graph(graph, ColoringMethod::FirstFitByDegree);
    ASSERT_EQ(result.colorOf(3), 1U);
    ASSERT_EQ(result.colorOf(1), 2U);
}

TEST_CASE(Coloring_DsaturCountsDistinctNeighborColors) {
    Graph<Weight> graph;
    add_vertices(graph, 6);
    const VertexId edges[][2] = {{1,3}, {1,4}, {1,5}, {2,3}, {2,5}, {2,6}, {3,6}, {4,5}, {4,6}};
    for (const auto& edge : edges) {
        ASSERT_TRUE(graph.addEdge(edge[0], edge[1], defaultWeight));
    }
    const auto result = color_graph(graph, ColoringMethod::Dsatur);
    ASSERT_EQ(result.colorCount, 3U);
    ASSERT_EQ(result.colorOf(5), 3U);
}

TEST_CASE(Coloring_ResultOutlivesGraph) {
    std::optional<ColoringResult> result;
    {
        Graph<Weight> graph;
        add_vertices(graph, 1);
        result = color_graph(graph, ColoringMethod::Dsatur);
    }
    ASSERT_EQ(result->colorOf(1), 1U);
}
