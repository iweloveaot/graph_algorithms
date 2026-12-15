#pragma once

#include "test_helpers.h"

#include <limits>

TEST_CASE(Graph_Empty) {
    Graph<Weight> graph;
    ASSERT_EQ(graph.vertexCount(), 0U);
    ASSERT_EQ(graph.edgeCount(), 0U);
    ASSERT_EQ(graph.vertexSlotCount(), 1U);
    ASSERT_FALSE(graph.hasVertex(noVertex));
    ASSERT_FALSE(graph.hasEdge(noEdge));
}

TEST_CASE(Graph_AddVertex) {
    Graph<Weight> graph;
    ASSERT_EQ(graph.addVertex(), 1U);
    ASSERT_EQ(graph.vertexCount(), 1U);
    ASSERT_EQ(graph.vertexSlotCount(), 2U);
    ASSERT_TRUE(graph.hasVertex(1));
}

TEST_CASE(Graph_VertexIdNotReused) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    ASSERT_EQ(graph.addVertex(), 4U);
    ASSERT_FALSE(graph.hasVertex(2));
}

TEST_CASE(Graph_RemoveInvalidVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(graph.removeVertex(0), CoreError::InvalidVertex);
    assert_error(graph.removeVertex(8), CoreError::InvalidVertex);
    ASSERT_EQ(graph.vertexCount(), 3U);
}

TEST_CASE(Graph_RemoveIsolatedVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    assert_error(graph.removeVertex(2), CoreError::InvalidVertex);
    ASSERT_EQ(graph.vertexCount(), 2U);
    ASSERT_EQ(graph.vertexSlotCount(), 4U);
}

TEST_CASE(Graph_AddEdgeDefaultWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_EQ(graph.addEdge(2, 1, defaultWeight), 1U);
    const auto edge = graph.edge(1);
    ASSERT_TRUE(edge);
    ASSERT_EQ(edge->id, 1U);
    ASSERT_EQ(edge->first, 2U);
    ASSERT_EQ(edge->second, 1U);
    ASSERT_EQ(edge->weight, defaultWeight);
    ASSERT_EQ(graph.edgeCount(), 1U);
}

TEST_CASE(Graph_AddEdgeZeroWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 0));
    ASSERT_EQ(graph.edge(1)->weight, 0);
}

TEST_CASE(Graph_AddEdgeMaximumWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    const Weight limit = std::numeric_limits<Weight>::max();
    ASSERT_TRUE(graph.addEdge(1, 2, limit));
    ASSERT_EQ(graph.edge(1)->weight, limit);
}

TEST_CASE(Graph_StoresNegativeWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, -1));
    ASSERT_EQ(graph.edge(1).value().weight, -1);
}

TEST_CASE(Graph_StoresWideWeight) {
    Graph<std::uint64_t> graph;
    add_vertices(graph, 3);
    const auto weight = std::numeric_limits<std::uint64_t>::max();
    ASSERT_TRUE(graph.addEdge(1, 2, weight));
    ASSERT_EQ(graph.edge(1).value().weight, weight);
}

TEST_CASE(Graph_RejectLoop) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(graph.addEdge(1, 1, defaultWeight), CoreError::LoopNotAllowed);
    ASSERT_EQ(graph.edgeCount(), 0U);
}

TEST_CASE(Graph_RejectMissingEndpoint) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(graph.addEdge(1, 0, defaultWeight), CoreError::InvalidVertex);
    assert_error(graph.addEdge(4, 1, defaultWeight), CoreError::InvalidVertex);
    ASSERT_EQ(graph.edgeCount(), 0U);
}

TEST_CASE(Graph_RejectDeletedEndpoint) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    assert_error(graph.addEdge(1, 2, defaultWeight), CoreError::InvalidVertex);
}

TEST_CASE(Graph_ParallelEdges) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_EQ(graph.addEdge(1, 2, 3), 1U);
    ASSERT_EQ(graph.addEdge(2, 1, 3), 2U);
    ASSERT_EQ(graph.addEdge(1, 2, 9), 3U);
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{1, 2, 3}));
    ASSERT_EQ(incident_ids(graph, 2), (std::vector<EdgeId>{1, 2, 3}));
}

TEST_CASE(Graph_ReadMissingEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(graph.edge(0), CoreError::InvalidEdge);
    assert_error(graph.edge(99), CoreError::InvalidEdge);
}

TEST_CASE(Graph_ReadRemovedEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(1));
    assert_error(graph.edge(1), CoreError::InvalidEdge);
}

TEST_CASE(Graph_SetEdgeWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 3));
    ASSERT_TRUE(graph.addEdge(1, 2, 4));
    ASSERT_EQ(graph.setEdgeWeight(2, 0), true);
    ASSERT_EQ(graph.edge(1)->weight, 3);
    ASSERT_EQ(graph.edge(2)->weight, 0);
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{1, 2}));
}

TEST_CASE(Graph_SetSameWeight) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 8));
    ASSERT_EQ(graph.setEdgeWeight(1, 8), false);
}

TEST_CASE(Graph_SetWeightOnMissingEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    assert_error(graph.setEdgeWeight(1, 8), CoreError::InvalidEdge);
}

TEST_CASE(Graph_ChangesTextWeight) {
    Graph<std::string> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, "north"));
    ASSERT_EQ(graph.setEdgeWeight(1, "south"), true);
    ASSERT_EQ(graph.setEdgeWeight(1, "south"), false);
    ASSERT_EQ(graph.edge(1).value().weight, "south");
}

struct TestWeightLabel {
    explicit TestWeightLabel(int value) : value(value) {}
    TestWeightLabel(const TestWeightLabel&) = default;
    TestWeightLabel& operator=(const TestWeightLabel&) = delete;
    int value;
};

TEST_CASE(Graph_WeightNeedsNoDefaultConstructorOrAssignment) {
    Graph<TestWeightLabel> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, TestWeightLabel(4)));
    ASSERT_TRUE(graph.addEdge(2, 3, TestWeightLabel(6)));
    ASSERT_TRUE(graph.setEdgeWeight(1, TestWeightLabel(5)));
    ASSERT_EQ(graph.edge(1).value().weight.value, 5);
    ASSERT_EQ(graph.edge(2).value().weight.value, 6);
}

struct TestTrackedWeight {
    explicit TestTrackedWeight(int& liveCount, bool failOnCopy = false)
        : liveCount(liveCount), failOnCopy(failOnCopy) {
        ++liveCount;
    }

    TestTrackedWeight(const TestTrackedWeight& other)
        : liveCount(other.liveCount), failOnCopy(other.failOnCopy) {
        if (failOnCopy) {
            throw std::runtime_error("Weight copy failed");
        }
        ++liveCount;
    }

    ~TestTrackedWeight() {
        --liveCount;
    }

    int& liveCount;
    bool failOnCopy;
};

TEST_CASE(Graph_ReleasesWeightsAfterGrowingEdgeTable) {
    int liveCount = 0;
    const TestTrackedWeight weight(liveCount);
    {
        Graph<TestTrackedWeight> graph;
        add_vertices(graph, 2);
        for (int index = 0; index < 10; ++index) {
            ASSERT_TRUE(graph.addEdge(1, 2, weight));
        }
        ASSERT_EQ(liveCount, 11);
    }
    ASSERT_EQ(liveCount, 1);
}

TEST_CASE(Graph_ReleasesWeightWhenRemovingEdge) {
    int liveCount = 0;
    const TestTrackedWeight weight(liveCount);
    Graph<TestTrackedWeight> graph;
    add_vertices(graph, 2);
    ASSERT_EQ(graph.addEdge(1, 2, weight), 1U);

    ASSERT_TRUE(graph.removeEdge(1));
    ASSERT_EQ(liveCount, 1);
}

TEST_CASE(Graph_KeepsOldWeightWhenReplacementCopyFails) {
    int oldCount = 0;
    int newCount = 0;
    const TestTrackedWeight oldWeight(oldCount);
    const TestTrackedWeight newWeight(newCount, true);
    Graph<TestTrackedWeight> graph;
    add_vertices(graph, 2);
    ASSERT_EQ(graph.addEdge(1, 2, oldWeight), 1U);

    assert_error(graph.setEdgeWeight(1, newWeight), CoreError::ElementOperationFailed);
    ASSERT_EQ(oldCount, 2);
    ASSERT_EQ(newCount, 1);
    ASSERT_TRUE(graph.edge(1));
}

TEST_CASE(Graph_RemoveOnlyEdge) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(1));
    ASSERT_EQ(graph.edgeCount(), 0U);
    ASSERT_TRUE(incident_ids(graph, 1).empty());
    ASSERT_TRUE(incident_ids(graph, 2).empty());
}

TEST_CASE(Graph_RemoveIncidentHead) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 1, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(1));
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{2, 3}));
    ASSERT_EQ(incident_ids(graph, 2), (std::vector<EdgeId>{2, 3}));
}

TEST_CASE(Graph_RemoveIncidentMiddle) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 1, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(2));
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{1, 3}));
    ASSERT_EQ(incident_ids(graph, 2), (std::vector<EdgeId>{1, 3}));
}

TEST_CASE(Graph_RemoveIncidentTail) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 1, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(3));
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{1, 2}));
    ASSERT_EQ(incident_ids(graph, 2), (std::vector<EdgeId>{1, 2}));
}

TEST_CASE(Graph_RemoveEdgeTwice) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(1));
    assert_error(graph.removeEdge(1), CoreError::InvalidEdge);
}

TEST_CASE(Graph_RemoveEdgeWithUnknownId) {
    Graph<Weight> graph;
    add_vertices(graph, 2);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    assert_error(graph.removeEdge(8), CoreError::InvalidEdge);
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{1}));
}

TEST_CASE(Graph_EdgeIdNotReused) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(1));
    ASSERT_EQ(graph.addEdge(1, 2, defaultWeight), 2U);
}

TEST_CASE(Graph_RemoveVertexCascades) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 1, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, defaultWeight));
    ASSERT_EQ(graph.addEdge(1, 3, defaultWeight), 4U);
    ASSERT_TRUE(graph.removeVertex(2));
    ASSERT_EQ(graph.edgeCount(), 1U);
    ASSERT_EQ(incident_ids(graph, 1), (std::vector<EdgeId>{4}));
    ASSERT_EQ(incident_ids(graph, 3), (std::vector<EdgeId>{4}));
}

TEST_CASE(Graph_TraverseVerticesById) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.removeVertex(2));
    std::vector<VertexId> ids;
    graph.forEachVertex(ReadVertexIds{ids});
    ASSERT_EQ(ids, (std::vector<VertexId>{1, 3}));
}

TEST_CASE(Graph_TraverseEdgesById) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 3, defaultWeight));
    ASSERT_TRUE(graph.addEdge(2, 3, defaultWeight));
    ASSERT_TRUE(graph.removeEdge(2));
    std::vector<EdgeId> ids;
    graph.forEachEdge(ReadEdgeIds{ids});
    ASSERT_EQ(ids, (std::vector<EdgeId>{1, 3}));
}

TEST_CASE(Graph_TraverseIsolatedVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(incident_ids(graph, 1).empty());
}

struct ReadIncidentDetails {
    std::vector<VertexId>& neighbors;
    std::vector<Weight>& weights;
    void operator()(EdgeId, VertexId neighbor, Weight weight) const {
        neighbors.push_back(neighbor);
        weights.push_back(weight);
    }
};

TEST_CASE(Graph_TraverseIncidentNeighborsAndWeights) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 2, 8));
    ASSERT_TRUE(graph.addEdge(2, 3, 0));
    std::vector<VertexId> neighbors;
    std::vector<Weight> weights;
    ASSERT_TRUE(graph.forEachIncidentEdge(2, ReadIncidentDetails{neighbors, weights}));
    ASSERT_EQ(neighbors, (std::vector<VertexId>{1, 3}));
    ASSERT_EQ(weights, (std::vector<Weight>{8, 0}));
}

TEST_CASE(Graph_TraverseMissingVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    std::vector<EdgeId> ids;
    assert_error(graph.forEachIncidentEdge(9, ReadIncidentIds{ids}), CoreError::InvalidVertex);
    ASSERT_TRUE(ids.empty());
}

TEST_CASE(Graph_DistinctNeighborsInEncounterOrder) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, defaultWeight));
    ASSERT_TRUE(graph.addEdge(1, 2, defaultWeight));
    ASSERT_TRUE(graph.addEdge(3, 1, defaultWeight));
    DynamicArray<VertexId> neighbors;
    DynamicArray<std::uint8_t> marks;
    ASSERT_TRUE(marks.resize(graph.vertexSlotCount()));
    ASSERT_TRUE(graph.collectDistinctNeighbors(1, neighbors, marks));
    ASSERT_EQ(neighbors.size(), 2U);
    ASSERT_EQ(neighbors[0], 3U);
    ASSERT_EQ(neighbors[1], 2U);
    ASSERT_TRUE(graph.collectDistinctNeighbors(2, neighbors, marks));
    ASSERT_EQ(neighbors.size(), 1U);
    ASSERT_EQ(neighbors[0], 1U);
    ASSERT_EQ(marks[1], 0);
    ASSERT_EQ(marks[2], 0);
    ASSERT_EQ(marks[3], 0);
}

TEST_CASE(Graph_DistinctNeighborsForIsolatedVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    DynamicArray<VertexId> neighbors;
    DynamicArray<std::uint8_t> marks;
    ASSERT_TRUE(marks.resize(graph.vertexSlotCount()));
    ASSERT_TRUE(neighbors.pushBack(2));
    ASSERT_TRUE(graph.collectDistinctNeighbors(1, neighbors, marks));
    ASSERT_TRUE(neighbors.empty());
}

TEST_CASE(Graph_DistinctNeighborsRejectWrongMarksSize) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    DynamicArray<VertexId> neighbors;
    DynamicArray<std::uint8_t> marks;
    assert_error(graph.collectDistinctNeighbors(1, neighbors, marks), CoreError::InvalidMarksSize);
}

TEST_CASE(Graph_DistinctNeighborsRejectInvalidVertex) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    DynamicArray<VertexId> neighbors;
    DynamicArray<std::uint8_t> marks;
    assert_error(graph.collectDistinctNeighbors(0, neighbors, marks), CoreError::InvalidVertex);
}

TEST_CASE(Graph_Swap) {
    Graph<Weight> graph;
    add_vertices(graph, 3);
    ASSERT_TRUE(graph.addEdge(1, 3, 7));
    Graph<Weight> other;
    add_vertices(other, 1);
    graph.swap(other);
    ASSERT_EQ(graph.vertexCount(), 1U);
    ASSERT_EQ(graph.edgeCount(), 0U);
    ASSERT_EQ(other.vertexCount(), 3U);
    ASSERT_EQ(other.edge(1)->weight, 7);
}
