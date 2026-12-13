#include "mainwindow.h"
#include "countdelegate.h"
#include "linkitem.h"
#include "shapeitem.h"

#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QSqlTableModel>
#include <QStatusBar>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Лабораторная: фигуры и связи");
    resize(1050, 650);

    // --- Сцена и view ---
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, 800, 600);

    m_view = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);

    // Таблица с данными из базы данных
    m_tableView = new QTableView;
    m_tableModel = nullptr;

    // --- Панель управления ---
    m_typeCombo = new QComboBox;
    m_typeCombo->addItem("Эллипс", static_cast<int>(ShapeType::Ellipse));
    m_typeCombo->addItem("Прямоугольник", static_cast<int>(ShapeType::Rectangle));
    m_typeCombo->addItem("Многоугольник", static_cast<int>(ShapeType::Polygon));

    m_widthSpin = new QSpinBox;
    m_widthSpin->setRange(20, 300);
    m_widthSpin->setValue(100);

    m_heightSpin = new QSpinBox;
    m_heightSpin->setRange(20, 300);
    m_heightSpin->setValue(60);

    m_addButton = new QPushButton("Добавить фигуру");
    m_linkButton = new QPushButton("Связать выделенные");
    m_deleteButton = new QPushButton("Удалить выбранную фигуру");

    // --- Элементы фильтрации таблицы ---
    m_filterIdSpin = new QSpinBox;
    m_filterIdSpin->setRange(0, 1000000);
    m_filterIdSpin->setSpecialValueText("Все");
    m_filterIdSpin->setValue(0);

    m_filterTypeCombo = new QComboBox;
    m_filterTypeCombo->addItem("Все типы", "");
    m_filterTypeCombo->addItem("Эллипс", "ellipse");
    m_filterTypeCombo->addItem("Прямоугольник", "rectangle");
    m_filterTypeCombo->addItem("Многоугольник", "polygon");

    m_filterMinCountSpin = new QSpinBox;
    m_filterMinCountSpin->setRange(0, 1000000);
    m_filterMinCountSpin->setSpecialValueText("Не задано");
    m_filterMinCountSpin->setValue(0);

    m_filterMaxCountSpin = new QSpinBox;
    m_filterMaxCountSpin->setRange(0, 1000000);
    m_filterMaxCountSpin->setSpecialValueText("Не задано");
    m_filterMaxCountSpin->setValue(0);

    QPushButton *applyFilterButton = new QPushButton("Применить фильтр");
    QPushButton *resetFilterButton = new QPushButton("Сбросить фильтры");

    QLabel *hint = new QLabel("Чтобы связать фигуры: выделите две фигуры "
                              "(Cmd + клик) и нажмите «Связать выделенные». "
                              "Чтобы удалить: выделите фигуру на сцене или "
                              "выберите строку в таблице.");
    hint->setWordWrap(true);

    QFormLayout *form = new QFormLayout;
    form->addRow("Тип:", m_typeCombo);
    form->addRow("Ширина:", m_widthSpin);
    form->addRow("Высота:", m_heightSpin);

    QVBoxLayout *panelLayout = new QVBoxLayout;
    panelLayout->addLayout(form);
    panelLayout->addWidget(m_addButton);
    panelLayout->addSpacing(20);
    panelLayout->addWidget(hint);
    panelLayout->addWidget(m_linkButton);
    panelLayout->addWidget(m_deleteButton);

    // --- Панель фильтрации ---
    panelLayout->addSpacing(20);

    QLabel *filterLabel = new QLabel("Фильтрация таблицы:");
    panelLayout->addWidget(filterLabel);

    QFormLayout *filterForm = new QFormLayout;
    filterForm->addRow("ID фигуры:", m_filterIdSpin);
    filterForm->addRow("Тип:", m_filterTypeCombo);
    filterForm->addRow("От количества:", m_filterMinCountSpin);
    filterForm->addRow("До количества:", m_filterMaxCountSpin);
    panelLayout->addLayout(filterForm);

    panelLayout->addWidget(applyFilterButton);
    panelLayout->addWidget(resetFilterButton);
    panelLayout->addStretch();

    QWidget *panel = new QWidget;
    panel->setLayout(panelLayout);
    panel->setFixedWidth(240);

    // --- Компоновка: сцена сверху, таблица снизу ---
    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addWidget(m_view, 3);

    QLabel *tableLabel = new QLabel("Данные из базы данных:");
    leftLayout->addWidget(tableLabel);
    leftLayout->addWidget(m_tableView, 1);

    QWidget *leftPanel = new QWidget;
    leftPanel->setLayout(leftLayout);

    // Панель управления справа
    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->addWidget(leftPanel, 1);
    mainLayout->addWidget(panel);

    QWidget *central = new QWidget;
    central->setLayout(mainLayout);
    setCentralWidget(central);

    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::onAddShape);
    connect(m_linkButton, &QPushButton::clicked, this, &MainWindow::onLinkShapes);
    connect(m_deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteShape);
    connect(applyFilterButton, &QPushButton::clicked,
            this, &MainWindow::onApplyFilter);
    connect(resetFilterButton, &QPushButton::clicked,
            this, &MainWindow::onResetFilter);

    // --- База данных ---
    if (!m_db.open("shapes.db")) {
        QMessageBox::critical(this, "Ошибка",
                              "Не удалось открыть базу данных:\n" + m_db.lastError());
        m_addButton->setEnabled(false);
        m_linkButton->setEnabled(false);
        m_deleteButton->setEnabled(false);
        applyFilterButton->setEnabled(false);
        resetFilterButton->setEnabled(false);
        return;
    }
    statusBar()->showMessage("База данных: "
                             + QFileInfo("shapes.db").absoluteFilePath());

    // Возвращаем на сцену данные, сохранённые в предыдущие запуски.
    // Сначала фигуры, потом связи (связям нужны уже созданные фигуры).
    const QList<ShapeRecord> shapes = m_db.loadShapes();
    for (const ShapeRecord &rec : shapes)
        addShapeToScene(rec);

    const QList<LinkRecord> links = m_db.loadLinks();
    for (const LinkRecord &rec : links) {
        ShapeItem *a = m_shapes.value(rec.shape1Id, nullptr);
        ShapeItem *b = m_shapes.value(rec.shape2Id, nullptr);
        if (a && b)
            addLinkToScene(rec.id, a, b);
    }

    setupTableModel();
}

void MainWindow::onAddShape()
{
    qreal w = m_widthSpin->value();
    qreal h = m_heightSpin->value();
    ShapeType type = static_cast<ShapeType>(m_typeCombo->currentData().toInt());

    // Случайное место на сцене, чтобы фигуры не лежали друг на друге
    qreal x = QRandomGenerator::global()->bounded(150, 650);
    qreal y = QRandomGenerator::global()->bounded(100, 500);

    // Сначала записываем в базу: она выдаёт id
    int id = m_db.addShape(type, w, h, x, y);
    if (id < 0) {
        QMessageBox::warning(this, "Ошибка",
                             "Не удалось сохранить фигуру:\n" + m_db.lastError());
        return;
    }

    // Затем создаём объект на сцене с этим id
    ShapeRecord rec = {id, type, w, h, x, y};
    addShapeToScene(rec);
    refreshTable();
}

void MainWindow::onLinkShapes()
{
    // Среди выделенных объектов отбираем фигуры
    QList<ShapeItem *> selected;
    const QList<QGraphicsItem *> items = m_scene->selectedItems();
    for (QGraphicsItem *item : items) {
        ShapeItem *shape = dynamic_cast<ShapeItem *>(item);
        if (shape)
            selected.append(shape);
    }

    if (selected.size() != 2) {
        QMessageBox::information(this, "Связь",
                                 "Выделите ровно две фигуры (Cmd + клик).");
        return;
    }

    ShapeItem *a = selected[0];
    ShapeItem *b = selected[1];

    if (a->isLinkedTo(b)) {
        QMessageBox::information(this, "Связь", "Эти фигуры уже связаны.");
        return;
    }

    // Сначала база, потом сцена (как и при добавлении фигуры)
    int id = m_db.addLink(a->id(), b->id());
    if (id < 0) {
        QMessageBox::warning(this, "Ошибка",
                             "Не удалось сохранить связь:\n" + m_db.lastError());
        return;
    }
    addLinkToScene(id, a, b);
    refreshTable();
}

void MainWindow::addShapeToScene(const ShapeRecord &rec)
{
    // Создаём фигуру нужного класса, но храним её как ShapeItem*
    ShapeItem *item = nullptr;
    switch (rec.type) {
    case ShapeType::Ellipse:
        item = new EllipseItem(rec.id, rec.width, rec.height);
        break;
    case ShapeType::Rectangle:
        item = new RectItem(rec.id, rec.width, rec.height);
        break;
    case ShapeType::Polygon:
        item = new PolygonItem(rec.id, rec.width, rec.height);
        break;
    }
    if (!item)
        return;

    item->setPos(rec.x, rec.y);
    m_scene->addItem(item);   // с этого момента сцена владеет фигурой
    m_shapes.insert(rec.id, item);
}

void MainWindow::addLinkToScene(int id, ShapeItem *a, ShapeItem *b)
{
    LinkItem *link = new LinkItem(id, a, b);
    m_scene->addItem(link);
}

void MainWindow::onDeleteShape()
{
    // Получаем все выделенные объекты сцены
    // (выбор строки в таблице тоже выделяет фигуру на сцене)
    const QList<QGraphicsItem *> items = m_scene->selectedItems();

    // Оставляем только фигуры
    QList<ShapeItem *> selected;
    for (QGraphicsItem *item : items) {
        ShapeItem *shape = dynamic_cast<ShapeItem *>(item);
        if (shape)
            selected.append(shape);
    }

    // Для удаления должна быть выбрана ровно одна фигура
    if (selected.size() != 1) {
        QMessageBox::information(
            this, "Удаление",
            "Выделите ровно одну фигуру на сцене или выберите строку в таблице.");
        return;
    }

    ShapeItem *shape = selected[0];
    int id = shape->id();

    // Сначала удаляем запись из базы данных (связи удалятся каскадом)
    if (!m_db.deleteShape(id)) {
        QMessageBox::warning(
            this, "Ошибка",
            "Не удалось удалить фигуру из базы данных:\n" + m_db.lastError());
        return;
    }

    // Удаляем фигуру из словаря
    m_shapes.remove(id);

    // Удаляем фигуру со сцены.
    // Её деструктор автоматически удалит все связанные линии.
    m_scene->removeItem(shape);
    delete shape;

    // Обновляем таблицу: строка исчезает, у остальных пересчитываются
    // «связанные фигуры» и «количество»
    refreshTable();

    statusBar()->showMessage(QString("Фигура №%1 удалена").arg(id), 3000);
}

void MainWindow::setupTableModel()
{
    m_tableModel = new QSqlTableModel(this);

    // Используем SQL-представление вместо обычной таблицы
    m_tableModel->setTable("shape_view");
    m_tableModel->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // Загружаем данные
    m_tableModel->select();

    // Подключаем модель к таблице
    m_tableView->setModel(m_tableModel);

    // Настраиваем заголовки
    m_tableModel->setHeaderData(0, Qt::Horizontal, "ID");
    m_tableModel->setHeaderData(1, Qt::Horizontal, "Тип фигуры");
    m_tableModel->setHeaderData(2, Qt::Horizontal, "Связанные фигуры");
    m_tableModel->setHeaderData(3, Qt::Horizontal, "Количество");

    // Настраиваем внешний вид
    m_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // Делегат: колонка 3 «Количество» рисуется иконками, а не числом
    m_tableView->setItemDelegateForColumn(3, new CountDelegate(this));

    // Когда пользователь выбирает строку, выделяем фигуру на сцене.
    // Подключаем после setModel(): именно тогда у таблицы появляется
    // её модель выделения.
    connect(m_tableView->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, &MainWindow::onTableRowChanged);
}

void MainWindow::onTableRowChanged(const QModelIndex &current, const QModelIndex &)
{
    // После обновления модели текущей строки может не быть: ничего не делаем
    if (!current.isValid() || !m_tableModel)
        return;

    int id = m_tableModel->data(m_tableModel->index(current.row(), 0)).toInt();

    m_scene->clearSelection();
    ShapeItem *shape = m_shapes.value(id, nullptr);
    if (shape)
        shape->setSelected(true);
}

void MainWindow::refreshTable()
{
    if (m_tableModel)
        m_tableModel->select();
}

// Применение фильтров к таблице
void MainWindow::onApplyFilter()
{
    if (!m_tableModel)
        return;

    int minCount = m_filterMinCountSpin->value();
    int maxCount = m_filterMaxCountSpin->value();

    // Проверяем правильность диапазона
    if (minCount > 0 && maxCount > 0 && minCount > maxCount) {
        QMessageBox::warning(this, "Ошибка фильтрации",
                             "Минимальное количество не может быть "
                             "больше максимального.");
        return;
    }

    QStringList conditions;

    // Фильтр по ID
    if (m_filterIdSpin->value() > 0)
        conditions << QString("id = %1").arg(m_filterIdSpin->value());

    // Фильтр по типу фигуры
    QString type = m_filterTypeCombo->currentData().toString();
    if (!type.isEmpty())
        conditions << QString("type = '%1'").arg(type);

    // Фильтр по количеству фигур такого типа
    if (minCount > 0)
        conditions << QString("type_count >= %1").arg(minCount);
    if (maxCount > 0)
        conditions << QString("type_count <= %1").arg(maxCount);

    // Условие SQL. Записи в базе не удаляются: меняется только
    // то, что показывает модель.
    m_tableModel->setFilter(conditions.join(" AND "));
    m_tableModel->select();
}

// Сброс всех фильтров
void MainWindow::onResetFilter()
{
    m_filterIdSpin->setValue(0);
    m_filterTypeCombo->setCurrentIndex(0);
    m_filterMinCountSpin->setValue(0);
    m_filterMaxCountSpin->setValue(0);

    if (m_tableModel) {
        m_tableModel->setFilter("");
        m_tableModel->select();
    }
}