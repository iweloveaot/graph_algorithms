#pragma once

#include <QGraphicsView>

#include "EditorTypes.hpp"

class GraphController;
class GraphScene;
class MainWindow;

class GraphView : public QGraphicsView {
public:
    GraphView(GraphScene& scene, GraphController& controller, MainWindow& window);

    void showTool(EditorTool tool);
    void zoomBy(qreal factor);
    void resetViewport();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;

private:
    GraphScene& graphScene_;
    GraphController& controller_;
    MainWindow& window_;
    VertexId draggedVertex_ = noVertex;
    QPointF dragOffset_;
    QPoint lastPanPoint_;
    bool panning_ = false;
    qreal zoom_ = 1;
};
