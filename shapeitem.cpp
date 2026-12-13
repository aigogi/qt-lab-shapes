#include "shapeitem.h"
#include "linkitem.h"

#include <QPainter>
#include <cmath>

// ---------- ShapeItem (общая часть) ----------

ShapeItem::ShapeItem(int id, qreal width, qreal height)
    : m_id(id), m_width(width), m_height(height)
{
    // Фигуру можно выделять, двигать мышью, и она сообщает об изменении
    // положения (это нужно, чтобы линии следовали за фигурой)
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
}

ShapeItem::~ShapeItem()
{
    // Делаем копию списка: деструктор каждой линии сам удаляет себя
    // из m_links, и менять список во время обхода нельзя.
    const QList<LinkItem *> links = m_links;
    for (LinkItem *link : links)
        delete link;
}

// Центр фигуры находится в точке (0, 0) её собственной системы координат.
QRectF ShapeItem::bodyRect() const
{
    return QRectF(-m_width / 2, -m_height / 2, m_width, m_height);
}

// Область перерисовки чуть больше фигуры, чтобы поместилась толстая рамка
QRectF ShapeItem::boundingRect() const
{
    return bodyRect().adjusted(-2, -2, 2, 2);
}

void ShapeItem::prepareStyle(QPainter *painter, const QColor &fill) const
{
    // Выделенная фигура обводится красным, обычная чёрным
    QPen pen(isSelected() ? Qt::red : Qt::black);
    pen.setWidth(2);
    painter->setPen(pen);
    painter->setBrush(fill);
}

void ShapeItem::drawLabel(QPainter *painter) const
{
    painter->setPen(Qt::black);
    painter->drawText(bodyRect(), Qt::AlignCenter, QString::number(m_id));
}

void ShapeItem::addLink(LinkItem *link)
{
    m_links.append(link);
}

void ShapeItem::removeLink(LinkItem *link)
{
    m_links.removeAll(link);
}

bool ShapeItem::isLinkedTo(const ShapeItem *other) const
{
    for (const LinkItem *link : m_links) {
        if (link->first() == other || link->second() == other)
            return true;
    }
    return false;
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    // Фигура сдвинулась: пусть все её линии пересчитают координаты
    if (change == QGraphicsItem::ItemPositionHasChanged) {
        for (LinkItem *link : m_links)
            link->updatePosition();
    }
    return QGraphicsItem::itemChange(change, value);
}

// ---------- EllipseItem ----------

EllipseItem::EllipseItem(int id, qreal width, qreal height)
    : ShapeItem(id, width, height)
{
}

void EllipseItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    prepareStyle(painter, QColor(173, 216, 230));   // голубой
    painter->drawEllipse(bodyRect());
    drawLabel(painter);
}

// ---------- RectItem ----------

RectItem::RectItem(int id, qreal width, qreal height)
    : ShapeItem(id, width, height)
{
}

void RectItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    prepareStyle(painter, QColor(144, 238, 144));   // зелёный
    painter->drawRect(bodyRect());
    drawLabel(painter);
}

// ---------- PolygonItem ----------

PolygonItem::PolygonItem(int id, qreal width, qreal height)
    : ShapeItem(id, width, height)
{
    // Правильный шестиугольник, вписанный в прямоугольник width x height:
    // 6 вершин на эллипсе через каждые 60 градусов
    const double pi = 3.14159265358979323846;
    for (int i = 0; i < 6; ++i) {
        double angle = i * 60.0 * pi / 180.0;
        m_polygon << QPointF(width / 2 * std::cos(angle),
                             height / 2 * std::sin(angle));
    }
}

void PolygonItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    prepareStyle(painter, QColor(255, 200, 120));   // оранжевый
    painter->drawPolygon(m_polygon);
    drawLabel(painter);
}