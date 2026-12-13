#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

struct EdgeInfo {
    EdgeId id;
    VertexId first;
    VertexId second;
    Weight weight;
};

class Graph {
public:
    // The reserved slot at index 0 is allocated on the first insertion.
    Graph() = default;

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    Graph(Graph&&) = delete;
    Graph& operator=(Graph&&) = delete;

    std::expected<VertexId, CoreError> addVertex();
    std::expected<EdgeId, CoreError> addEdge(VertexId a, VertexId b, std::int64_t weight = defaultWeight);
    std::expected<void, CoreError> removeVertex(VertexId vertex);
    std::expected<void, CoreError> removeEdge(EdgeId edge);
    std::expected<bool, CoreError> setEdgeWeight(EdgeId edge, std::int64_t weight);

    bool hasVertex(VertexId vertex) const;
    bool hasEdge(EdgeId edge) const;
    std::size_t vertexCount() const;
    std::size_t edgeCount() const;
    // Counts the reserved slot at index 0 even when the graph is empty.
    std::size_t vertexSlotCount() const;
    std::expected<EdgeInfo, CoreError> edge(EdgeId id) const;

    // Visit active records in increasing ID order. Visitors must not modify this graph.
    template<class Visitor>
    void forEachVertex(Visitor&& visit) const
    {
        for (std::size_t index = 1; index < vertices_.size(); ++index) {
            if (vertices_[index].active) {
                visit(static_cast<VertexId>(index));
            }
        }
    }

    template<class Visitor>
    void forEachEdge(Visitor&& visit) const
    {
        for (std::size_t index = 1; index < edges_.size(); ++index) {
            const EdgeSlot& slot = edges_[index];
            if (slot.active) {
                visit(EdgeInfo{static_cast<EdgeId>(index), slot.first, slot.second, slot.weight});
            }
        }
    }

    template<class Visitor>
    std::expected<void, CoreError> forEachIncidentEdge(VertexId vertex, Visitor&& visit) const
    {
        if (!hasVertex(vertex)) {
            return std::unexpected(CoreError::InvalidVertex);
        }

        EdgeId current = vertices_[vertex].firstEdge;
        while (current != noEdge) {
            const IncidentEdge incident = incidentAt(vertex, current);
            visit(current, incident.neighbor, incident.weight);
            current = incident.next;
        }
        return {};
    }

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
        bool active = false;
        VertexId first = noVertex;
        VertexId second = noVertex;
        Weight weight = defaultWeight;
        AdjacencyLinks atFirst;
        AdjacencyLinks atSecond;
    };

    struct IncidentEdge {
        VertexId neighbor;
        Weight weight;
        EdgeId next;
    };

    static bool isValidWeight(std::int64_t weight);
    static AdjacencyLinks& linksFor(EdgeSlot& edge, VertexId vertex);
    static void resetNeighborMarks(const DynamicArray<VertexId>& neighbors, DynamicArray<std::uint8_t>& marks);

    IncidentEdge incidentAt(VertexId vertex, EdgeId edge) const;
    void appendIncident(VertexId vertex, EdgeId edge);
    void unlinkIncident(VertexId vertex, EdgeId edge);
    void removeActiveEdge(EdgeId edge);

    DynamicArray<VertexSlot> vertices_;
    DynamicArray<EdgeSlot> edges_;
    std::size_t activeVertices_ = 0;
    std::size_t activeEdges_ = 0;
};
