#pragma once

#include <cstdint>
#include <expected>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

template<class TWeight>
struct EdgeInfo {
    EdgeId id;
    VertexId first;
    VertexId second;
    TWeight weight;
};

template<class TWeight>
class Graph {
public:
    // The reserved slot at index 0 is allocated on the first insertion.
    Graph() = default;
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    Graph(Graph&&) = delete;
    Graph& operator=(Graph&&) = delete;

    std::expected<VertexId, CoreError> addVertex();
    std::expected<EdgeId, CoreError> addEdge(VertexId a, VertexId b, const TWeight& weight);
    std::expected<void, CoreError> removeVertex(VertexId vertex);
    std::expected<void, CoreError> removeEdge(EdgeId edge);
    std::expected<bool, CoreError> setEdgeWeight(EdgeId edge, const TWeight& weight);

    bool hasVertex(VertexId vertex) const;
    bool hasEdge(EdgeId edge) const;
    std::uint32_t vertexCount() const;
    std::uint32_t edgeCount() const;
    // Counts the reserved slot at index 0 even when the graph is empty.
    std::uint64_t vertexSlotCount() const;
    std::expected<EdgeInfo<TWeight>, CoreError> edge(EdgeId id) const;

    // Visit active records in increasing ID order. Visitors must not modify this graph.
    template<class Visitor>
    void forEachVertex(Visitor&& visit) const;

    template<class Visitor>
    void forEachEdge(Visitor&& visit) const;

    template<class Visitor>
    std::expected<void, CoreError> forEachIncidentEdge(VertexId vertex, Visitor&& visit) const;

    // marks must have vertexSlotCount() zeroed entries. The used marks are reset on exit.
    std::expected<void, CoreError> collectDistinctNeighbors(
        VertexId vertex, DynamicArray<VertexId>& out, DynamicArray<std::uint8_t>& marks) const;

    void swap(Graph& other) noexcept;

private:
    struct AdjacencyLinks {
        EdgeId prev = noEdge;
        EdgeId next = noEdge;
    };

    struct VertexSlot {
        bool active = false;
        EdgeId firstEdge = noEdge;
        EdgeId lastEdge = noEdge;
    };

    struct EdgeSlot {
        // Graph owns the record. Growing the array copies only its address.
        const EdgeInfo<TWeight>* info = nullptr;
        AdjacencyLinks atFirst;
        AdjacencyLinks atSecond;
    };

    struct IncidentEdge {
        VertexId neighbor;
        const TWeight& weight;
        EdgeId next;
    };

    static std::expected<const EdgeInfo<TWeight>*, CoreError> makeEdgeInfo(
        EdgeId id, VertexId first, VertexId second, const TWeight& weight);
    static AdjacencyLinks& linksFor(EdgeSlot& edge, VertexId vertex);
    static void resetNeighborMarks(const DynamicArray<VertexId>& neighbors, DynamicArray<std::uint8_t>& marks);

    IncidentEdge incidentAt(VertexId vertex, EdgeId edge) const;
    void appendIncident(VertexId vertex, EdgeId edge);
    void unlinkIncident(VertexId vertex, EdgeId edge);
    void removeActiveEdge(EdgeId edge);

    DynamicArray<VertexSlot> vertices_;
    DynamicArray<EdgeSlot> edges_;
    std::uint32_t activeVertices_ = 0;
    std::uint32_t activeEdges_ = 0;
};

#include "Graph.tpp"
