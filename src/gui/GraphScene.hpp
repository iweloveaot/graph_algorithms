#pragma once

#include <QGraphicsScene>
#include <QHash>
#include <QList>
#include <QMap>

#include "EditorTypes.hpp"
#include "graph_project/Coloring.hpp"
#include "graph_project/ShortestPaths.hpp"

class EdgeItem;
class GraphDocument;
class VertexItem;

class GraphScene : public QGraphicsScene {
public:
    explicit GraphScene(QObject* parent = nullptr);

    void rebuild(const GraphDocument& document);
    void updateVertexGeometry(const GraphDocument& document, VertexId vertex);
    void setSelection(Selection selection, VertexId pending, VertexId source, VertexId target);
    void showColoring(const ColoringResult& coloring);
    void showPath(const Path& path);
    void clearResult();

    Selection selectionAt(QPointF point) const;
    QPointF vertexPosition(VertexId vertex) const;
    bool hasVertices() const;

private:
    using EdgeGroup = QPair<VertexId, VertexId>;

    void updateGroup(const GraphDocument& document, EdgeGroup group, const QList<EdgeId>& edges);

    QHash<VertexId, VertexItem*> vertices_;
    QHash<EdgeId, EdgeItem*> edges_;
    QMap<EdgeGroup, QList<EdgeId>> groups_;
};
