#include "GraphScene.hpp"

#include <cmath>
#include <QLineF>

#include "GraphDocument.hpp"
#include "GraphItems.hpp"

struct DrawVertex {
    GraphScene& scene;
    const GraphDocument& document;
    QHash<VertexId, VertexItem*>& vertices;

    void operator()(VertexId vertex) const
    {
        auto* item = new VertexItem(vertex, document.label(vertex));
        item->setPos(document.position(vertex));
        scene.addItem(item);
        vertices.insert(vertex, item);
    }
};

struct DrawEdge {
    GraphScene& scene;
    const GraphDocument& document;
    QHash<EdgeId, EdgeItem*>& edges;
    QMap<QPair<VertexId, VertexId>, QList<EdgeId>>& groups;

    void operator()(const EdgeInfo<Weight>& edge) const
    {
        auto* item = new EdgeItem(edge, document.edgeCaption(edge));
        scene.addItem(item);
        edges.insert(edge.id, item);
        const VertexId first = qMin(edge.first, edge.second);
        const VertexId second = qMax(edge.first, edge.second);
        groups[QPair<VertexId, VertexId>{first, second}].append(edge.id);
    }
};

GraphScene::GraphScene(QObject* parent) : QGraphicsScene(parent)
{
    setSceneRect(-1600, -1200, 3200, 2400);
}

void GraphScene::rebuild(const GraphDocument& document)
{
    vertices_.clear();
    edges_.clear();
    groups_.clear();
    clear();

    document.graph().forEachVertex(DrawVertex{*this, document, vertices_});
    document.graph().forEachEdge(DrawEdge{*this, document, edges_, groups_});
    for (auto group = groups_.constBegin(); group != groups_.constEnd(); ++group) {
        updateGroup(document, group.key(), group.value());
    }
    update();
}

void GraphScene::updateVertexGeometry(const GraphDocument& document, VertexId vertex)
{
    VertexItem* item = vertices_.value(vertex);
    if (item == nullptr) {
        return;
    }
    item->setPos(document.position(vertex));
    for (auto group = groups_.constBegin(); group != groups_.constEnd(); ++group) {
        if (group.key().first == vertex || group.key().second == vertex) {
            updateGroup(document, group.key(), group.value());
        }
    }
}

void GraphScene::updateGroup(const GraphDocument& document, EdgeGroup group, const QList<EdgeId>& edges)
{
    const QPointF first = document.position(group.first);
    const QPointF second = document.position(group.second);
    const QPointF delta = second - first;
    const qreal length = QLineF(first, second).length();

    for (qsizetype index = 0; index < edges.size(); ++index) {
        const qreal center = static_cast<qreal>(edges.size() - 1) / 2;
        const qreal offset = (static_cast<qreal>(index) - center) * 48;
        QPainterPath path(first);
        if (length < 0.001) {
            const qreal height = 88 + std::abs(offset) / 3;
            path.cubicTo(first + QPointF(offset - 63, -height),
                         first + QPointF(offset + 63, -height), second);
        } else if (offset == 0) {
            path.lineTo(second);
        } else {
            const QPointF perpendicular(-delta.y() / length, delta.x() / length);
            path.quadTo((first + second) / 2 + perpendicular * (2 * offset), second);
        }
        EdgeItem* item = edges_.value(edges[index]);
        item->setGeometry(path, path.pointAtPercent(0.5));
    }
}

void GraphScene::setSelection(Selection selection, VertexId pending, VertexId source, VertexId target)
{
    for (VertexItem* item : vertices_) {
        const VertexId id = item->id();
        item->setSelectionState(selection.kind == SelectionKind::Vertex && selection.id == id,
                                pending == id, source == id, target == id);
    }
    for (EdgeItem* item : edges_) {
        item->setSelectionState(selection.kind == SelectionKind::Edge && selection.id == item->id());
    }
}

void GraphScene::showColoring(const ColoringResult& coloring)
{
    for (EdgeItem* item : edges_) {
        item->setOnPath(false);
    }
    for (VertexItem* item : vertices_) {
        item->setResult(coloring.colorOf(item->id()).value_or(noColor), false);
    }
}

void GraphScene::showPath(const Path& path)
{
    clearResult();
    for (std::uint64_t index = 0; index < path.vertices.size(); ++index) {
        VertexItem* item = vertices_.value(path.vertices[index]);
        if (item != nullptr) {
            item->setResult(noColor, true);
        }
    }
    for (std::uint64_t index = 0; index < path.edges.size(); ++index) {
        EdgeItem* item = edges_.value(path.edges[index]);
        if (item != nullptr) {
            item->setOnPath(true);
        }
    }
}

void GraphScene::clearResult()
{
    for (VertexItem* item : vertices_) {
        item->setResult(noColor, false);
    }
    for (EdgeItem* item : edges_) {
        item->setOnPath(false);
    }
}

Selection GraphScene::selectionAt(QPointF point) const
{
    const auto atPoint = items(point, Qt::IntersectsItemShape, Qt::DescendingOrder);
    for (QGraphicsItem* item : atPoint) {
        if (const auto* vertex = qgraphicsitem_cast<VertexItem*>(item)) {
            return {SelectionKind::Vertex, vertex->id()};
        }
        if (const auto* edge = qgraphicsitem_cast<EdgeItem*>(item)) {
            return {SelectionKind::Edge, edge->id()};
        }
    }
    return {};
}

QPointF GraphScene::vertexPosition(VertexId vertex) const
{
    const VertexItem* item = vertices_.value(vertex);
    if (item == nullptr) {
        return {};
    }
    return item->pos();
}

bool GraphScene::hasVertices() const
{
    return !vertices_.isEmpty();
}
