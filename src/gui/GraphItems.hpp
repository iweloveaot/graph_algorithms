#pragma once

#include <QFont>
#include <QGraphicsItem>
#include <QPainterPath>
#include <QString>

#include "graph_project/Graph.hpp"

class VertexItem : public QGraphicsItem {
public:
    enum { Type = UserType + 1 };

    VertexItem(VertexId id, const QString& label);
    int type() const override;
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    VertexId id() const;
    void setSelectionState(bool selected, bool pending, bool source, bool target);
    void setResult(ColorId color, bool onPath);

private:
    void refreshTooltip();

    VertexId id_;
    QString label_;
    ColorId color_ = noColor;
    bool onPath_ = false;
    bool selected_ = false;
    bool pending_ = false;
    bool source_ = false;
    bool target_ = false;
};

class EdgeItem : public QGraphicsItem {
public:
    enum { Type = UserType + 2 };

    EdgeItem(const EdgeInfo<Weight>& edge, const QString& caption);
    int type() const override;
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    EdgeId id() const;
    void setGeometry(const QPainterPath& path, QPointF labelCenter);
    void setSelectionState(bool selected);
    void setOnPath(bool onPath);

private:
    void refreshStacking();

    EdgeId id_;
    QString weightText_;
    QFont labelFont_;
    QPainterPath path_;
    QRectF labelRect_;
    QRectF bounds_;
    bool onPath_ = false;
    bool selected_ = false;
};
