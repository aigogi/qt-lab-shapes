#ifndef LINKITEM_H
#define LINKITEM_H

#include <QGraphicsLineItem>

class ShapeItem;

// Линия-связь между двумя фигурами
class LinkItem : public QGraphicsLineItem
{
public:
    LinkItem(int id, ShapeItem *first, ShapeItem *second);
    ~LinkItem() override;

    int id() const { return m_id; }
    ShapeItem *first() const { return m_first; }
    ShapeItem *second() const { return m_second; }

    // Пересчитывает концы линии по текущему положению фигур
    void updatePosition();

private:
    int m_id;
    ShapeItem *m_first;
    ShapeItem *m_second;
};

#endif // LINKITEM_H