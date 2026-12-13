#include "linkitem.h"
#include "shapeitem.h"

#include <QPen>

LinkItem::LinkItem(int id, ShapeItem *first, ShapeItem *second)
    : m_id(id), m_first(first), m_second(second)
{
    setPen(QPen(Qt::darkGray, 2));
    setZValue(-1);   // линия рисуется под фигурами

    // Сообщаем фигурам, что у них появилась связь
    m_first->addLink(this);
    m_second->addLink(this);

    updatePosition();
}

LinkItem::~LinkItem()
{
    // При удалении линии фигуры должны её "забыть"
    m_first->removeLink(this);
    m_second->removeLink(this);
}

void LinkItem::updatePosition()
{
    // Центр каждой фигуры находится в её позиции на сцене
    setLine(QLineF(m_first->scenePos(), m_second->scenePos()));
}