#ifndef SHAPEITEM_H
#define SHAPEITEM_H

#include <QColor>
#include <QGraphicsItem>
#include <QList>
#include <QPolygonF>

class LinkItem;

// Типы фигур, которые умеет создавать приложение
enum class ShapeType { Ellipse, Rectangle, Polygon };

// Базовый класс для всех фигур на сцене.
// Он абстрактный: создать просто ShapeItem нельзя,
// нужно создавать EllipseItem, RectItem или PolygonItem.
class ShapeItem : public QGraphicsItem
{
public:
    ShapeItem(int id, qreal width, qreal height);
    ~ShapeItem() override;   // удаляет все связи этой фигуры

    int id() const { return m_id; }
    qreal width() const { return m_width; }
    qreal height() const { return m_height; }

    // Чистая виртуальная функция: каждый наследник обязан её реализовать
    virtual ShapeType shapeType() const = 0;

    QRectF boundingRect() const override;

    // --- Работа со связями ---
    void addLink(LinkItem *link);
    void removeLink(LinkItem *link);
    bool isLinkedTo(const ShapeItem *other) const;

protected:
    QRectF bodyRect() const;                          // прямоугольник фигуры
    void prepareStyle(QPainter *painter, const QColor &fill) const;
    void drawLabel(QPainter *painter) const;          // рисует номер фигуры

    // Qt вызывает при изменениях фигуры (например, при перемещении)
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    int m_id;
    qreal m_width;
    qreal m_height;
    QList<LinkItem *> m_links;   // все линии, подключённые к этой фигуре
};

class EllipseItem : public ShapeItem
{
public:
    EllipseItem(int id, qreal width, qreal height);
    ShapeType shapeType() const override { return ShapeType::Ellipse; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;
};

class RectItem : public ShapeItem
{
public:
    RectItem(int id, qreal width, qreal height);
    ShapeType shapeType() const override { return ShapeType::Rectangle; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;
};

class PolygonItem : public ShapeItem
{
public:
    PolygonItem(int id, qreal width, qreal height);
    ShapeType shapeType() const override { return ShapeType::Polygon; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;

private:
    QPolygonF m_polygon;   // вершины многоугольника (шестиугольник)
};

#endif // SHAPEITEM_H