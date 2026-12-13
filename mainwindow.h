#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>

#include "database.h"

class QGraphicsScene;
class QGraphicsView;
class QComboBox;
class QSpinBox;
class QPushButton;
class QTableView;
class QSqlTableModel;
class QModelIndex;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAddShape();    // кнопка «Добавить фигуру»
    void onLinkShapes();  // кнопка «Связать выделенные»
    void onDeleteShape(); // кнопка «Удалить выбранную фигуру»
    void onApplyFilter(); // кнопка «Применить фильтр»
    void onResetFilter(); // кнопка «Сбросить фильтры»
    // Выбрана строка в таблице: выделяем соответствующую фигуру на сцене
    void onTableRowChanged(const QModelIndex &current, const QModelIndex &previous);

private:
    // Создаёт графический объект по записи и кладёт его на сцену
    void addShapeToScene(const ShapeRecord &rec);
    // Создаёт линию между двумя фигурами и кладёт её на сцену
    void addLinkToScene(int id, ShapeItem *a, ShapeItem *b);
    // Создаёт и настраивает модель таблицы
    void setupTableModel();
    // Обновляет данные таблицы
    void refreshTable();

    Database m_db;             // работа с базой данных

    QGraphicsScene *m_scene;   // сцена: хранит все фигуры и линии
    QGraphicsView *m_view;     // «окно», через которое видна сцена
    QMap<int, ShapeItem *> m_shapes;   // id фигуры -> фигура на сцене

    QComboBox *m_typeCombo;    // выбор типа фигуры
    QSpinBox *m_widthSpin;     // ширина
    QSpinBox *m_heightSpin;    // высота

    // Элементы фильтрации таблицы
    QSpinBox *m_filterIdSpin;
    QComboBox *m_filterTypeCombo;
    QSpinBox *m_filterMinCountSpin;
    QSpinBox *m_filterMaxCountSpin;

    QPushButton *m_addButton;
    QPushButton *m_linkButton;
    QPushButton *m_deleteButton;

    QTableView *m_tableView;
    QSqlTableModel *m_tableModel;
};

#endif // MAINWINDOW_H