#include "countdelegate.h"

#include <QPainter>
#include <QPolygonF>
#include <cmath>

CountDelegate::CountDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

// Сколько иконок нарисовать для данного количества фигур
static int iconsForCount(int count)
{
    if (count <= 0)  return 0;
    if (count <= 3)  return 1;
    if (count <= 10) return 2;
    return 3;
}

void CountDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    // Подсветка фона, если строка выбрана
    if (option.state & QStyle::State_Selected)
        painter->fillRect(option.rect, option.palette.highlight());

    // Число фигур берём из этой ячейки, а тип фигуры из соседней
    // ячейки той же строки (колонка 1 «Тип фигуры»)
    int count = index.data().toInt();
    QString type = index.sibling(index.row(), 1).data().toString();

    int icons = iconsForCount(count);

    // Размер иконки и расположение: иконки выстраиваются по центру ячейки
    const int size = qMin(option.rect.height() - 6, 22);
    const int gap = 4;
    const int totalWidth = icons * size + (icons - 1) * gap;
    const int startX = option.rect.left() + (option.rect.width() - totalWidth) / 2;
    const int y = option.rect.top() + (option.rect.height() - size) / 2;

    // Цвет иконки такой же, как у фигуры на сцене
    QColor fill(173, 216, 230);                       // эллипс: голубой
    if (type == "rectangle")
        fill = QColor(144, 238, 144);                 // прямоугольник: зелёный
    else if (type == "polygon")
        fill = QColor(255, 200, 120);                 // многоугольник: оранжевый

    painter->save();   // запоминаем настройки painter, чтобы потом вернуть
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(Qt::black, 1.5));
    painter->setBrush(fill);

    for (int i = 0; i < icons; ++i) {
        QRectF r(startX + i * (size + gap), y, size, size);

        if (type == "rectangle") {
            painter->drawRect(r);
        } else if (type == "polygon") {
            // Шестиугольник, вписанный в квадрат r
            const double pi = 3.14159265358979323846;
            QPolygonF hex;
            for (int k = 0; k < 6; ++k) {
                double angle = k * 60.0 * pi / 180.0;
                hex << QPointF(r.center().x() + r.width() / 2 * std::cos(angle),
                               r.center().y() + r.height() / 2 * std::sin(angle));
            }
            painter->drawPolygon(hex);
        } else {
            painter->drawEllipse(r);
        }
    }

    painter->restore();
}