#include <concepts>
#include <limits>
#include <new>
#include <utility>

template<class TWeight>
Graph<TWeight>::~Graph()
{
    for (std::uint64_t index = 1; index < edges_.size(); ++index) {
        delete edges_[index].info;
    }
}

template<class TWeight>
std::expected<const EdgeInfo<TWeight>*, CoreError> Graph<TWeight>::makeEdgeInfo(
    EdgeId id, VertexId first, VertexId second, const TWeight& weight)
{
    try {
        const auto info = new (std::nothrow) const EdgeInfo<TWeight>{id, first, second, weight};
        if (info == nullptr) {
            return std::unexpected(CoreError::OutOfMemory);
        }
        return info;
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class TWeight>
std::expected<VertexId, CoreError> Graph<TWeight>::addVertex()
{
    const std::uint64_t nextId = vertexSlotCount();
    if (nextId > std::numeric_limits<VertexId>::max()) {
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

template<class TWeight>
std::expected<EdgeId, CoreError> Graph<TWeight>::addEdge(VertexId a, VertexId b, const TWeight& weight)
{
    if (!hasVertex(a) || !hasVertex(b)) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    if (a == b) {
        return std::unexpected(CoreError::LoopNotAllowed);
    }

    std::uint64_t nextId = edges_.size();
    if (nextId == 0) {
        nextId = 1;
    }
    if (nextId > std::numeric_limits<EdgeId>::max()) {
        return std::unexpected(CoreError::CapacityExceeded);
    }

    const EdgeId id = static_cast<EdgeId>(nextId);
    const auto info = makeEdgeInfo(id, a, b, weight);
    if (!info) {
        return std::unexpected(info.error());
    }
    const auto resized = edges_.resize(nextId + 1);
    if (!resized) {
        delete *info;
        return std::unexpected(resized.error());
    }

    edges_[id].info = *info;
    appendIncident(a, id);
    appendIncident(b, id);
    ++activeEdges_;
    return id;
}

template<class TWeight>
std::expected<void, CoreError> Graph<TWeight>::removeVertex(VertexId vertex)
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

template<class TWeight>
std::expected<void, CoreError> Graph<TWeight>::removeEdge(EdgeId edge)
{
    if (!hasEdge(edge)) {
        return std::unexpected(CoreError::InvalidEdge);
    }

    removeActiveEdge(edge);
    return {};
}

template<class TWeight>
std::expected<bool, CoreError> Graph<TWeight>::setEdgeWeight(EdgeId edge, const TWeight& weight)
{
    if (!hasEdge(edge)) {
        return std::unexpected(CoreError::InvalidEdge);
    }

    EdgeSlot& slot = edges_[edge];
    try {
        if constexpr (std::equality_comparable<TWeight>) {
            if (slot.info->weight == weight) {
                return false;
            }
        }
        const auto updated = makeEdgeInfo(edge, slot.info->first, slot.info->second, weight);
        if (!updated) {
            return std::unexpected(updated.error());
        }
        delete slot.info;
        slot.info = *updated;
        return true;
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class TWeight>
bool Graph<TWeight>::hasVertex(VertexId vertex) const
{
    if (vertex == noVertex || vertex >= vertices_.size()) {
        return false;
    }
    return vertices_[vertex].active;
}

template<class TWeight>
bool Graph<TWeight>::hasEdge(EdgeId edge) const
{
    if (edge == noEdge || edge >= edges_.size()) {
        return false;
    }
    return edges_[edge].info != nullptr;
}

template<class TWeight>
std::uint32_t Graph<TWeight>::vertexCount() const
{
    return activeVertices_;
}

template<class TWeight>
std::uint32_t Graph<TWeight>::edgeCount() const
{
    return activeEdges_;
}

template<class TWeight>
std::uint64_t Graph<TWeight>::vertexSlotCount() const
{
    if (vertices_.empty()) {
        return 1;
    }
    return vertices_.size();
}

template<class TWeight>
std::expected<EdgeInfo<TWeight>, CoreError> Graph<TWeight>::edge(EdgeId id) const
{
    if (!hasEdge(id)) {
        return std::unexpected(CoreError::InvalidEdge);
    }

    try {
        return *edges_[id].info;
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class TWeight>
std::expected<void, CoreError> Graph<TWeight>::collectDistinctNeighbors(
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

template<class TWeight>
void Graph<TWeight>::swap(Graph& other) noexcept
{
    vertices_.swap(other.vertices_);
    edges_.swap(other.edges_);
    std::swap(activeVertices_, other.activeVertices_);
    std::swap(activeEdges_, other.activeEdges_);
}

template<class TWeight>
typename Graph<TWeight>::AdjacencyLinks& Graph<TWeight>::linksFor(EdgeSlot& edge, VertexId vertex)
{
    if (edge.info->first == vertex) {
        return edge.atFirst;
    }
    return edge.atSecond;
}

template<class TWeight>
void Graph<TWeight>::resetNeighborMarks(const DynamicArray<VertexId>& neighbors, DynamicArray<std::uint8_t>& marks)
{
    for (std::uint64_t index = 0; index < neighbors.size(); ++index) {
        marks[neighbors[index]] = 0;
    }
}

template<class TWeight>
typename Graph<TWeight>::IncidentEdge Graph<TWeight>::incidentAt(VertexId vertex, EdgeId edge) const
{
    const EdgeSlot& slot = edges_[edge];
    if (slot.info->first == vertex) {
        return IncidentEdge{slot.info->second, slot.info->weight, slot.atFirst.next};
    }
    return IncidentEdge{slot.info->first, slot.info->weight, slot.atSecond.next};
}

template<class TWeight>
void Graph<TWeight>::appendIncident(VertexId vertex, EdgeId edge)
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

template<class TWeight>
void Graph<TWeight>::unlinkIncident(VertexId vertex, EdgeId edge)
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

template<class TWeight>
void Graph<TWeight>::removeActiveEdge(EdgeId edge)
{
    EdgeSlot& slot = edges_[edge];
    unlinkIncident(slot.info->first, edge);
    unlinkIncident(slot.info->second, edge);
    delete slot.info;
    slot.info = nullptr;
    --activeEdges_;
}

template<class TWeight>
template<class Visitor>
void Graph<TWeight>::forEachVertex(Visitor&& visit) const
{
    for (std::uint64_t index = 1; index < vertices_.size(); ++index) {
        if (vertices_[index].active) {
            visit(static_cast<VertexId>(index));
        }
    }
}

template<class TWeight>
template<class Visitor>
void Graph<TWeight>::forEachEdge(Visitor&& visit) const
{
    for (std::uint64_t index = 1; index < edges_.size(); ++index) {
        const EdgeSlot& slot = edges_[index];
        if (slot.info) {
            visit(*slot.info);
        }
    }
}

template<class TWeight>
template<class Visitor>
std::expected<void, CoreError> Graph<TWeight>::forEachIncidentEdge(VertexId vertex, Visitor&& visit) const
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
