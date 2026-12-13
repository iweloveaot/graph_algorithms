#include "graph_project/Graph.hpp"

#include <limits>
#include <utility>

std::expected<VertexId, CoreError> Graph::addVertex()
{
    const std::size_t nextId = vertexSlotCount();
    if (nextId > std::numeric_limits<VertexId>::max() || nextId == std::numeric_limits<std::size_t>::max()) {
        return std::unexpected(CoreError::CapacityExceeded);
    }

    // On the first insertion, resize creates both the reserved row and the new vertex.
    const auto resized = vertices_.resize(nextId + 1);
    if (!resized) {
        return std::unexpected(resized.error());
    }

    vertices_[nextId].active = true;
    ++activeVertices_;
    return static_cast<VertexId>(nextId);
}

std::expected<EdgeId, CoreError> Graph::addEdge(VertexId a, VertexId b, std::int64_t weight)
{
    if (!hasVertex(a) || !hasVertex(b)) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    if (a == b) {
        return std::unexpected(CoreError::LoopNotAllowed);
    }
    if (!isValidWeight(weight)) {
        return std::unexpected(CoreError::InvalidWeight);
    }

    std::size_t nextId = edges_.size();
    if (nextId == 0) {
        nextId = 1;
    }
    if (nextId > std::numeric_limits<EdgeId>::max() || nextId == std::numeric_limits<std::size_t>::max()) {
        return std::unexpected(CoreError::CapacityExceeded);
    }

    const auto resized = edges_.resize(nextId + 1);
    if (!resized) {
        return std::unexpected(resized.error());
    }

    EdgeSlot& slot = edges_[nextId];
    slot.active = true;
    slot.first = a;
    slot.second = b;
    slot.weight = static_cast<Weight>(weight);

    const EdgeId id = static_cast<EdgeId>(nextId);
    appendIncident(a, id);
    appendIncident(b, id);
    ++activeEdges_;
    return id;
}

std::expected<void, CoreError> Graph::removeVertex(VertexId vertex)
{
    if (!hasVertex(vertex)) {
        return std::unexpected(CoreError::InvalidVertex);
    }

    VertexSlot& slot = vertices_[vertex];
    while (slot.firstEdge != noEdge) {
        removeActiveEdge(slot.firstEdge);
    }

    slot.active = false;
    --activeVertices_;
    return {};
}

std::expected<void, CoreError> Graph::removeEdge(EdgeId edge)
{
    if (!hasEdge(edge)) {
        return std::unexpected(CoreError::InvalidEdge);
    }

    removeActiveEdge(edge);
    return {};
}

std::expected<bool, CoreError> Graph::setEdgeWeight(EdgeId edge, std::int64_t weight)
{
    if (!hasEdge(edge)) {
        return std::unexpected(CoreError::InvalidEdge);
    }
    if (!isValidWeight(weight)) {
        return std::unexpected(CoreError::InvalidWeight);
    }

    EdgeSlot& slot = edges_[edge];
    const Weight newWeight = static_cast<Weight>(weight);
    if (slot.weight == newWeight) {
        return false;
    }

    slot.weight = newWeight;
    return true;
}

bool Graph::hasVertex(VertexId vertex) const
{
    if (vertex == noVertex || vertex >= vertices_.size()) {
        return false;
    }
    return vertices_[vertex].active;
}

bool Graph::hasEdge(EdgeId edge) const
{
    if (edge == noEdge || edge >= edges_.size()) {
        return false;
    }
    return edges_[edge].active;
}

std::size_t Graph::vertexCount() const
{
    return activeVertices_;
}

std::size_t Graph::edgeCount() const
{
    return activeEdges_;
}

std::size_t Graph::vertexSlotCount() const
{
    if (vertices_.empty()) {
        return 1;
    }
    return vertices_.size();
}

std::expected<EdgeInfo, CoreError> Graph::edge(EdgeId id) const
{
    if (!hasEdge(id)) {
        return std::unexpected(CoreError::InvalidEdge);
    }

    const EdgeSlot& slot = edges_[id];
    return EdgeInfo{id, slot.first, slot.second, slot.weight};
}

std::expected<void, CoreError> Graph::collectDistinctNeighbors(
    VertexId vertex, DynamicArray<VertexId>& out, DynamicArray<std::uint8_t>& marks) const
{
    if (!hasVertex(vertex)) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    if (marks.size() != vertexSlotCount()) {
        return std::unexpected(CoreError::InvalidMarksSize);
    }

    out.clear();
    EdgeId current = vertices_[vertex].firstEdge;
    while (current != noEdge) {
        const IncidentEdge incident = incidentAt(vertex, current);
        const VertexId neighbor = incident.neighbor;
        if (marks[neighbor] == 0) {
            const auto added = out.pushBack(neighbor);
            if (!added) {
                resetNeighborMarks(out, marks);
                out.clear();
                return added;
            }
            marks[neighbor] = 1;
        }
        current = incident.next;
    }

    resetNeighborMarks(out, marks);
    return {};
}

void Graph::swap(Graph& other) noexcept
{
    vertices_.swap(other.vertices_);
    edges_.swap(other.edges_);
    std::swap(activeVertices_, other.activeVertices_);
    std::swap(activeEdges_, other.activeEdges_);
}

bool Graph::isValidWeight(std::int64_t weight)
{
    return weight >= 0 && weight <= std::numeric_limits<Weight>::max();
}

Graph::AdjacencyLinks& Graph::linksFor(EdgeSlot& edge, VertexId vertex)
{
    if (edge.first == vertex) {
        return edge.atFirst;
    }
    return edge.atSecond;
}

void Graph::resetNeighborMarks(const DynamicArray<VertexId>& neighbors, DynamicArray<std::uint8_t>& marks)
{
    for (std::size_t index = 0; index < neighbors.size(); ++index) {
        marks[neighbors[index]] = 0;
    }
}

Graph::IncidentEdge Graph::incidentAt(VertexId vertex, EdgeId edge) const
{
    const EdgeSlot& slot = edges_[edge];
    if (slot.first == vertex) {
        return IncidentEdge{slot.second, slot.weight, slot.atFirst.next};
    }
    return IncidentEdge{slot.first, slot.weight, slot.atSecond.next};
}

void Graph::appendIncident(VertexId vertex, EdgeId edge)
{
    VertexSlot& vertexSlot = vertices_[vertex];
    const EdgeId previous = vertexSlot.lastEdge;
    linksFor(edges_[edge], vertex).prev = previous;

    if (previous == noEdge) {
        vertexSlot.firstEdge = edge;
    } else {
        linksFor(edges_[previous], vertex).next = edge;
    }
    vertexSlot.lastEdge = edge;
}

void Graph::unlinkIncident(VertexId vertex, EdgeId edge)
{
    VertexSlot& vertexSlot = vertices_[vertex];
    const AdjacencyLinks links = linksFor(edges_[edge], vertex);

    if (links.prev == noEdge) {
        vertexSlot.firstEdge = links.next;
    } else {
        linksFor(edges_[links.prev], vertex).next = links.next;
    }

    if (links.next == noEdge) {
        vertexSlot.lastEdge = links.prev;
    } else {
        linksFor(edges_[links.next], vertex).prev = links.prev;
    }
}

void Graph::removeActiveEdge(EdgeId edge)
{
    EdgeSlot& slot = edges_[edge];
    unlinkIncident(slot.first, edge);
    unlinkIncident(slot.second, edge);
    slot.active = false;
    --activeEdges_;
}
