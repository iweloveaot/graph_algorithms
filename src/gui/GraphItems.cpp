#include "GraphItems.hpp"

#include <QColor>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPathStroker>
#include <QPen>

static QColor vertexColor(ColorId color)
{
    const QColor colors[] = {
        QColor("#b3cdfd"), QColor("#a4dfcd"), QColor("#f9cf8a"),
        QColor("#e6bcf6"), QColor("#f5b5c2"), QColor("#a0dfee")
    };
    if (color == noColor) {
        return QColor("#ffffff");
    }
    if (color <= 6) {
        return colors[color - 1];
    }
    const int hue = static_cast<int>((static_cast<std::uint64_t>(color) * 137) % 360);
    return QColor::fromHsv(hue, 90, 245);
}

static void paintMarker(QPainter* painter, const QRectF& rect, const QColor& color, const QString& text)
{
    painter->setPen(QPen(Qt::white, 1.5));
    painter->setBrush(color);
    painter->drawEllipse(rect);
    QFont font = painter->font();
    font.setPixelSize(10);
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(Qt::white);
    painter->drawText(rect, Qt::AlignCenter, text);
}

VertexItem::VertexItem(VertexId id, const QString& label)
    : id_(id), label_(label)
{
    setZValue(3);
    refreshTooltip();
}

int VertexItem::type() const
{
    return Type;
}

QRectF VertexItem::boundingRect() const
{
    return QRectF(-36, -36, 72, 72);
}

QPainterPath VertexItem::shape() const
{
    QPainterPath outline;
    outline.addEllipse(QRectF(-25, -25, 50, 50));
    return outline;
}

void VertexItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing);
    QColor border("#555555");
    QColor fill = vertexColor(color_);
    qreal width = 1.5;
    if (onPath_) {
        border = QColor("#087d70");
        fill = QColor("#d7f4ed");
        width = 2.5;
    }
    if (selected_) {
        border = QColor("#245dbd");
        width = 3;
    }
    if (pending_) {
        border = QColor("#a96312");
        width = 3;
    }
    painter->setPen(QPen(border, width));
    painter->setBrush(fill);
    painter->drawEllipse(QRectF(-22, -22, 44, 44));

    QFont font = painter->font();
    font.setBold(true);
    int fontSize = 17;
    if (label_.size() > 3) {
        fontSize = 11;
    }
    if (label_.size() > 6) {
        fontSize = 7;
    }
    font.setPixelSize(fontSize);
    painter->setFont(font);
    painter->setPen(Qt::black);
    painter->drawText(QRectF(-23, -22, 46, 44), Qt::AlignCenter, label_);

    if (source_) {
        paintMarker(painter, QRectF(-31, -30, 18, 18), QColor("#245dbd"), QStringLiteral("И"));
    }
    if (target_) {
        paintMarker(painter, QRectF(13, -30, 18, 18), QColor("#8145a5"), QStringLiteral("Ц"));
    }
}

VertexId VertexItem::id() const
{
    return id_;
}

void VertexItem::setSelectionState(bool selected, bool pending, bool source, bool target)
{
    selected_ = selected;
    pending_ = pending;
    source_ = source;
    target_ = target;
    refreshTooltip();
    update();
}

void VertexItem::setResult(ColorId color, bool onPath)
{
    color_ = color;
    onPath_ = onPath;
    refreshTooltip();
    update();
}

void VertexItem::refreshTooltip()
{
    QString text = QStringLiteral("Вершина %1 (№%2)").arg(label_).arg(id_);
    if (color_ != noColor) {
        text += QStringLiteral("\nЦвет %1").arg(color_);
    }
    if (source_) {
        text += QStringLiteral("\nИсточник");
    }
    if (target_) {
        text += QStringLiteral("\nЦель");
    }
    setToolTip(text);
}

EdgeItem::EdgeItem(const EdgeInfo<Weight>& edge, const QString& caption)
    : id_(edge.id), weightText_(QString::number(edge.weight))
{
    labelFont_.setPixelSize(14);
    setToolTip(QStringLiteral("Ребро %1\nВес %2").arg(caption, weightText_));
}

int EdgeItem::type() const
{
    return Type;
}

QRectF EdgeItem::boundingRect() const
{
    return bounds_;
}

QPainterPath EdgeItem::shape() const
{
    QPainterPathStroker stroker;
    stroker.setWidth(15);
    stroker.setCapStyle(Qt::RoundCap);
    QPainterPath labelShape;
    labelShape.addRect(labelRect_);
    return stroker.createStroke(path_).united(labelShape);
}

void EdgeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing);
    QColor line("#666666");
    QColor background(Qt::white);
    QColor text(Qt::black);
    qreal width = 1.6;
    if (onPath_) {
        line = QColor("#087d70");
        background = QColor("#ecfaf6");
        text = QColor("#066659");
        width = 3.2;
    }
    if (selected_ && !onPath_) {
        line = QColor("#245dbd");
        width = 2.6;
    }

    painter->setPen(QPen(line, width, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path_);

    QColor labelBorder = line;
    if (selected_) {
        labelBorder = QColor("#245dbd");
    }
    painter->setPen(QPen(labelBorder, 1));
    painter->setBrush(background);
    painter->drawRect(labelRect_);
    painter->setFont(labelFont_);
    painter->setPen(text);
    painter->drawText(labelRect_, Qt::AlignCenter, weightText_);
}

EdgeId EdgeItem::id() const
{
    return id_;
}

void EdgeItem::setGeometry(const QPainterPath& path, QPointF labelCenter)
{
    const QFontMetricsF metrics(labelFont_);
    const qreal width = qMax(29.0, metrics.horizontalAdvance(weightText_) + 16);
    prepareGeometryChange();
    path_ = path;
    labelRect_ = QRectF(labelCenter.x() - width / 2, labelCenter.y() - 13, width, 26);
    bounds_ = path.boundingRect().adjusted(-9, -9, 9, 9).united(labelRect_.adjusted(-2, -2, 2, 2));
    update();
}

void EdgeItem::setSelectionState(bool selected)
{
    selected_ = selected;
    refreshStacking();
}

void EdgeItem::setOnPath(bool onPath)
{
    onPath_ = onPath;
    refreshStacking();
}

void EdgeItem::refreshStacking()
{
    qreal layer = 0;
    if (onPath_) {
        layer = 1;
    }
    if (selected_) {
        layer = 2;
    }
    setZValue(layer);
    update();
}
