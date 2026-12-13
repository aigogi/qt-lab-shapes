#include "database.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

// ---- Вспомогательные функции: тип фигуры <-> текст в базе ----

static QString typeToString(ShapeType type)
{
    switch (type) {
    case ShapeType::Ellipse:   return "ellipse";
    case ShapeType::Rectangle: return "rectangle";
    case ShapeType::Polygon:   return "polygon";
    }
    return "ellipse";
}

static ShapeType typeFromString(const QString &text)
{
    if (text == "rectangle") return ShapeType::Rectangle;
    if (text == "polygon")   return ShapeType::Polygon;
    return ShapeType::Ellipse;
}

// ---- Методы класса ----

bool Database::open(const QString &path)
{
    // Создаём подключение по умолчанию к SQLite и указываем файл базы
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(path);

    if (!db.open()) {
        m_lastError = db.lastError().text();
        return false;
    }

    // В SQLite внешние ключи по умолчанию ВЫКЛЮЧЕНЫ и включаются для каждого
    // подключения отдельно. Без этой строки каскадное удаление связей не сработает.
    QSqlQuery query;
    query.exec("PRAGMA foreign_keys = ON");

    return createTables();
}

bool Database::createTables()
{
    QSqlQuery query;

    // Таблица фигур. AUTOINCREMENT гарантирует, что id не используется повторно,
    // даже если фигуру удалили.
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS shapes ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " type TEXT NOT NULL,"
        " width REAL NOT NULL,"
        " height REAL NOT NULL,"
        " x REAL NOT NULL,"
        " y REAL NOT NULL)");
    if (!ok) {
        m_lastError = query.lastError().text();
        return false;
    }

    // Таблица связей. ON DELETE CASCADE: при удалении фигуры из shapes
    // все её связи удаляются автоматически самой базой данных.
    ok = query.exec(
        "CREATE TABLE IF NOT EXISTS links ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " shape1_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
        " shape2_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE)");
    if (!ok) {
        m_lastError = query.lastError().text();
        return false;
    }

    // Представление для отображения фигур, их связей и количества по типам.
    ok = query.exec(
        "CREATE VIEW IF NOT EXISTS shape_view AS "
        "SELECT "
        "s.id AS id, "
        "s.type AS type, "
        "IFNULL(GROUP_CONCAT("
        "CASE "
        "WHEN l.shape1_id = s.id THEN l.shape2_id "
        "ELSE l.shape1_id "
        "END), '') AS linked_shapes, "
        "(SELECT COUNT(*) FROM shapes AS s2 "
        "WHERE s2.type = s.type) AS type_count "
        "FROM shapes AS s "
        "LEFT JOIN links AS l "
        "ON s.id = l.shape1_id OR s.id = l.shape2_id "
        "GROUP BY s.id, s.type"
    );

    if (!ok) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    return true;
}

int Database::addShape(ShapeType type, qreal width, qreal height, qreal x, qreal y)
{
    QSqlQuery query;
    query.prepare("INSERT INTO shapes (type, width, height, x, y) "
                  "VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(typeToString(type));
    query.addBindValue(width);
    query.addBindValue(height);
    query.addBindValue(x);
    query.addBindValue(y);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return -1;
    }

    // id, который база присвоила новой строке
    return query.lastInsertId().toInt();
}

int Database::addLink(int shape1Id, int shape2Id)
{
    QSqlQuery query;
    query.prepare("INSERT INTO links (shape1_id, shape2_id) VALUES (?, ?)");
    query.addBindValue(shape1Id);
    query.addBindValue(shape2Id);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool Database::deleteShape(int id)
{
    QSqlQuery query;

    query.prepare("DELETE FROM shapes WHERE id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    return true;
}

QList<ShapeRecord> Database::loadShapes() const
{
    QList<ShapeRecord> result;

    QSqlQuery query("SELECT id, type, width, height, x, y FROM shapes ORDER BY id");
    while (query.next()) {
        ShapeRecord rec;
        rec.id = query.value(0).toInt();
        rec.type = typeFromString(query.value(1).toString());
        rec.width = query.value(2).toDouble();
        rec.height = query.value(3).toDouble();
        rec.x = query.value(4).toDouble();
        rec.y = query.value(5).toDouble();
        result.append(rec);
    }
    return result;
}

QList<LinkRecord> Database::loadLinks() const
{
    QList<LinkRecord> result;

    QSqlQuery query("SELECT id, shape1_id, shape2_id FROM links ORDER BY id");
    while (query.next()) {
        LinkRecord rec;
        rec.id = query.value(0).toInt();
        rec.shape1Id = query.value(1).toInt();
        rec.shape2Id = query.value(2).toInt();
        result.append(rec);
    }
    return result;
}