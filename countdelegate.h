#ifndef COUNTDELEGATE_H
#define COUNTDELEGATE_H

#include <QStyledItemDelegate>

// Делегат для колонки «Количество»: вместо числа рисует иконки фигуры.
//   1..3  фигур  -> 1 иконка
//   4..10 фигур  -> 2 иконки
//   > 10  фигур  -> 3 иконки
class CountDelegate : public QStyledItemDelegate
{
public:
    explicit CountDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};

#endif // COUNTDELEGATE_H