#ifndef DATABASE_H
#define DATABASE_H

#include <QList>
#include <QString>

#include "shapeitem.h"   // нужен ShapeType

// Одна строка таблицы shapes
struct ShapeRecord
{
    int id;
    ShapeType type;
    qreal width;
    qreal height;
    qreal x;
    qreal y;
};

// Одна строка таблицы links
struct LinkRecord
{
    int id;
    int shape1Id;
    int shape2Id;
};

// Вся работа с SQLite сосредоточена в этом классе
class Database
{
public:
    // Открывает (или создаёт) файл базы и таблицы. Возвращает false при ошибке.
    bool open(const QString &path);

    // Добавляет фигуру и возвращает её id, который выдала база (или -1 при ошибке)
    int addShape(ShapeType type, qreal width, qreal height, qreal x, qreal y);

    // Добавляет связь между двумя фигурами, возвращает id связи (или -1)
    int addLink(int shape1Id, int shape2Id);
    // Удаляет фигуру по id. Связи удаляются автоматически через ON DELETE CASCADE.
    bool deleteShape(int id);
    // Читают все фигуры / все связи из базы
    QList<ShapeRecord> loadShapes() const;
    QList<LinkRecord> loadLinks() const;

    QString lastError() const { return m_lastError; }

private:
    bool createTables();

    QString m_lastError;
};

#endif // DATABASE_H