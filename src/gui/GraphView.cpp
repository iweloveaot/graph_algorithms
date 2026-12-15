#include "GraphView.hpp"

#include <cmath>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QWheelEvent>

#include "GraphController.hpp"
#include "GraphScene.hpp"
#include "MainWindow.hpp"

GraphView::GraphView(GraphScene& scene, GraphController& controller, MainWindow& window)
    : QGraphicsView(&scene, &window), graphScene_(scene), controller_(controller), window_(window)
{
    setObjectName(QStringLiteral("graphView"));
    setRenderHint(QPainter::Antialiasing);
    setTransformationAnchor(AnchorUnderMouse);
    setResizeAnchor(AnchorViewCenter);
    setBackgroundBrush(Qt::white);
    setMouseTracking(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumSize(460, 360);
    setAccessibleName(QStringLiteral("Рабочее поле графа"));
}

void GraphView::showTool(EditorTool tool)
{
    if (tool == EditorTool::SelectMove) {
        viewport()->setCursor(Qt::ArrowCursor);
    } else {
        viewport()->setCursor(Qt::CrossCursor);
    }
}

void GraphView::zoomBy(qreal factor)
{
    const qreal nextZoom = qBound(0.35, zoom_ * factor, 2.8);
    scale(nextZoom / zoom_, nextZoom / zoom_);
    zoom_ = nextZoom;
    window_.showZoom(qRound(zoom_ * 100));
}

void GraphView::resetViewport()
{
    resetTransform();
    zoom_ = 1;
    centerOn(0, 0);
    window_.showZoom(100);
}

void GraphView::mousePressEvent(QMouseEvent* event)
{
    const QPoint point = event->position().toPoint();
    if (event->button() == Qt::MiddleButton) {
        panning_ = true;
        lastPanPoint_ = point;
        viewport()->setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    const QPointF position = mapToScene(point);
    const Selection hit = graphScene_.selectionAt(position);
    if (controller_.tool() == EditorTool::SelectMove && hit.kind == SelectionKind::Vertex) {
        draggedVertex_ = hit.id;
        dragOffset_ = graphScene_.vertexPosition(hit.id) - position;
    }
    controller_.onCanvasClick(position, hit);
    event->accept();
}

void GraphView::mouseMoveEvent(QMouseEvent* event)
{
    const QPoint point = event->position().toPoint();
    if (panning_) {
        const QPoint delta = point - lastPanPoint_;
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        lastPanPoint_ = point;
        event->accept();
        return;
    }
    if (draggedVertex_ != noVertex && event->buttons().testFlag(Qt::LeftButton)) {
        controller_.onVertexDragged(draggedVertex_, mapToScene(point) + dragOffset_);
        event->accept();
        return;
    }
    QGraphicsView::mouseMoveEvent(event);
}

void GraphView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton && panning_) {
        panning_ = false;
        showTool(controller_.tool());
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton) {
        draggedVertex_ = noVertex;
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void GraphView::wheelEvent(QWheelEvent* event)
{
    const int steps = event->angleDelta().y();
    if (steps != 0) {
        zoomBy(std::pow(1.16, steps / 120.0));
    }
    event->accept();
}

void GraphView::drawForeground(QPainter* painter, const QRectF&)
{
    if (graphScene_.hasVertices()) {
        return;
    }
    painter->save();
    painter->translate(mapToScene(viewport()->rect().center()));
    painter->scale(1 / zoom_, 1 / zoom_);

    painter->setPen(QColor("#555555"));
    painter->drawText(QRectF(-170, -30, 340, 60), Qt::AlignCenter | Qt::TextWordWrap,
                      QStringLiteral("Выберите «Вершина» и щёлкните по полю или откройте готовый пример."));
    painter->restore();
}
