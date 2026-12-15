#pragma once

#include <QHash>
#include <QPointF>
#include <QString>

#include "graph_project/Graph.hpp"

class GraphDocument {
public:
    const Graph<Weight>& graph() const;
    QPointF position(VertexId vertex) const;
    QString label(VertexId vertex) const;
    QString vertexCaption(VertexId vertex) const;
    QString edgeCaption(const EdgeInfo<Weight>& edge) const;

    std::expected<VertexId, CoreError> addVertex(QPointF position, const QString& label = {});
    std::expected<EdgeId, CoreError> addEdge(VertexId a, VertexId b, std::int64_t weight = defaultWeight);
    std::expected<void, CoreError> removeVertex(VertexId vertex);
    std::expected<void, CoreError> removeEdge(EdgeId edge);
    std::expected<bool, CoreError> setEdgeWeight(EdgeId edge, std::int64_t weight);
    std::expected<void, CoreError> moveVertex(VertexId vertex, QPointF position);
    void swap(GraphDocument& other);

private:
    struct VertexLayout {
        QPointF position;
        QString label;
    };

    Graph<Weight> graph_;
    QHash<VertexId, VertexLayout> layout_;
};
