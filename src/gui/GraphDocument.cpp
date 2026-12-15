#include "GraphDocument.hpp"

#include <limits>
#include <new>

const Graph<Weight>& GraphDocument::graph() const
{
    return graph_;
}

QPointF GraphDocument::position(VertexId vertex) const
{
    const auto entry = layout_.constFind(vertex);
    if (entry == layout_.constEnd()) {
        return {};
    }
    return entry->position;
}

QString GraphDocument::label(VertexId vertex) const
{
    const auto entry = layout_.constFind(vertex);
    if (entry != layout_.constEnd() && !entry->label.isEmpty()) {
        return entry->label;
    }
    return QString::number(vertex);
}

QString GraphDocument::vertexCaption(VertexId vertex) const
{
    const QString id = QString::number(vertex);
    const QString text = label(vertex);
    if (text == id) {
        return QStringLiteral("№%1").arg(id);
    }
    return QStringLiteral("%1 · №%2").arg(text, id);
}

QString GraphDocument::edgeCaption(const EdgeInfo<Weight>& edge) const
{
    return QStringLiteral("№%1 · %2 — %3").arg(edge.id).arg(label(edge.first), label(edge.second));
}

std::expected<VertexId, CoreError> GraphDocument::addVertex(QPointF position, const QString& label)
{
    const auto added = graph_.addVertex();
    if (!added) {
        return std::unexpected(added.error());
    }

    try {
        layout_.insert(*added, VertexLayout{position, label});
    } catch (const std::bad_alloc&) {
        layout_.remove(*added);
        graph_.removeVertex(*added);
        return std::unexpected(CoreError::OutOfMemory);
    }
    return *added;
}

std::expected<EdgeId, CoreError> GraphDocument::addEdge(VertexId a, VertexId b, std::int64_t weight)
{
    if (weight < 0 || weight > std::numeric_limits<Weight>::max()) {
        return std::unexpected(CoreError::InvalidWeight);
    }
    return graph_.addEdge(a, b, static_cast<Weight>(weight));
}

std::expected<void, CoreError> GraphDocument::removeVertex(VertexId vertex)
{
    const auto removed = graph_.removeVertex(vertex);
    if (removed) {
        layout_.remove(vertex);
    }
    return removed;
}

std::expected<void, CoreError> GraphDocument::removeEdge(EdgeId edge)
{
    return graph_.removeEdge(edge);
}

std::expected<bool, CoreError> GraphDocument::setEdgeWeight(EdgeId edge, std::int64_t weight)
{
    if (weight < 0 || weight > std::numeric_limits<Weight>::max()) {
        return std::unexpected(CoreError::InvalidWeight);
    }
    return graph_.setEdgeWeight(edge, static_cast<Weight>(weight));
}

std::expected<void, CoreError> GraphDocument::moveVertex(VertexId vertex, QPointF position)
{
    const auto entry = layout_.find(vertex);
    if (entry == layout_.end()) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    entry->position = position;
    return {};
}

void GraphDocument::swap(GraphDocument& other)
{
    graph_.swap(other.graph_);
    layout_.swap(other.layout_);
}
