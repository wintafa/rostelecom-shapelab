#include "mainwindow.h"
#include "graphics.h"
#include "countdelegate.h"
#include "filters.h"
#include <QtWidgets>
#include <QSqlTableModel>
#include <QSqlError>
#include <algorithm>

MainWindow::MainWindow(Database &database) : db_(database) {
    setWindowTitle(QStringLiteral("ShapeLab — фигуры и связи")); resize(1280,850);
    buildUi(); reload();
}
void MainWindow::buildUi() {
    auto *central=new QWidget; auto *root=new QVBoxLayout(central); root->setContentsMargins(20,18,20,12); root->setSpacing(12);
    auto *title=new QLabel(QStringLiteral("ShapeLab  /  Фигуры и связи"));
    auto font=title->font(); font.setPointSize(21); font.setBold(true); title->setFont(font); root->addWidget(title);
    summary_=new QLabel; summary_->setObjectName("summary"); root->addWidget(summary_);
    auto *split=new QSplitter(Qt::Horizontal); root->addWidget(split,1);
    auto *panel=new QWidget; auto *controls=new QVBoxLayout(panel); controls->setContentsMargins(0,0,10,0);
    auto *newGroup=new QGroupBox(QStringLiteral("Новая фигура")); auto *form=new QFormLayout(newGroup);
    shapeType_=new QComboBox; shapeType_->setObjectName("shapeType");
    for (int i=0;i<3;++i) shapeType_->addItem(typeName(static_cast<ShapeType>(i)),i);
    auto spin=[](int from,int to,int value,const char *name) { auto *s=new QSpinBox; s->setRange(from,to); s->setValue(value); s->setObjectName(name); return s; };
    width_=spin(20,400,110,"shapeWidth"); height_=spin(20,400,80,"shapeHeight"); sides_=spin(3,12,5,"shapeSides");
    width_->setSuffix(QStringLiteral(" px")); height_->setSuffix(QStringLiteral(" px"));
    form->addRow(QStringLiteral("Тип"),shapeType_); form->addRow(QStringLiteral("Ширина"),width_);
    form->addRow(QStringLiteral("Высота"),height_); form->addRow(QStringLiteral("Стороны"),sides_); sides_->setEnabled(false);
    connect(shapeType_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int i){sides_->setEnabled(i==2);});
    auto *add=new QPushButton(QStringLiteral("+ Добавить фигуру")); add->setObjectName("addShape"); form->addRow(add);
    connect(add,&QPushButton::clicked,this,&MainWindow::addShape); controls->addWidget(newGroup);
    auto *actions=new QGroupBox(QStringLiteral("Выделение и связи")); auto *actionLayout=new QVBoxLayout(actions);
    selection_=new QLabel; actionLayout->addWidget(selection_);
    link_=new QPushButton(QStringLiteral("Связать две фигуры")); link_->setObjectName("linkShapes"); actionLayout->addWidget(link_);
    remove_=new QPushButton(QStringLiteral("Удалить выделенные")); remove_->setObjectName("removeShapes"); actionLayout->addWidget(remove_);
    connect(link_,&QPushButton::clicked,this,&MainWindow::linkShapes);
    connect(remove_,&QPushButton::clicked,this,&MainWindow::removeShapes); controls->addWidget(actions);
    auto *hint=new QLabel(QStringLiteral("Перетаскивайте фигуры мышью.\nCtrl (⌘ на Mac) + щелчок — выбрать несколько.\nМожно выделять рамкой.\n\nСвязи следуют за фигурами.\nИзменения сохраняются сразу."));
    hint->setWordWrap(true); hint->setObjectName("hint"); controls->addWidget(hint); controls->addStretch();
    panel->setMinimumWidth(255); panel->setMaximumWidth(330); split->addWidget(panel);
    auto *vertical=new QSplitter(Qt::Vertical); split->addWidget(vertical); split->setStretchFactor(1,1);
    scene_=new QGraphicsScene(this); scene_->setObjectName("scene"); scene_->setSceneRect(-300,-200,1800,1200);
    view_=new QGraphicsView(scene_); view_->setObjectName("canvas"); view_->setRenderHint(QPainter::Antialiasing);
    view_->setDragMode(QGraphicsView::RubberBandDrag); view_->setBackgroundBrush(QColor("#f5f7fb"));
    view_->setAlignment(Qt::AlignLeft|Qt::AlignTop); vertical->addWidget(view_);
    auto *bottom=new QWidget; auto *bottomLayout=new QVBoxLayout(bottom); bottomLayout->setContentsMargins(0,8,0,0);
    auto *filterGroup=new QGroupBox(QStringLiteral("Фильтр таблицы · данные остаются в базе"));
    auto *filters=new QGridLayout(filterGroup);
    ids_=new QLineEdit; ids_->setObjectName("filterIds"); ids_->setPlaceholderText(QStringLiteral("Например: 1, 3, 5-8")); ids_->setMaxLength(2000);
    filterType_=new QComboBox; filterType_->setObjectName("filterType"); filterType_->addItem(QStringLiteral("Все типы"),-1);
    for (int i=0;i<3;++i) filterType_->addItem(typeName(static_cast<ShapeType>(i)),i);
    minCount_=spin(0,1000000,0,"minCount"); maxCount_=spin(0,1000000,0,"maxCount");
    minCount_->setSpecialValueText(QStringLiteral("Любое")); maxCount_->setSpecialValueText(QStringLiteral("Без предела"));
    filters->addWidget(new QLabel(QStringLiteral("Номера фигур")),0,0); filters->addWidget(new QLabel(QStringLiteral("Тип")),0,1);
    filters->addWidget(new QLabel(QStringLiteral("Кол-во типа от")),0,2); filters->addWidget(new QLabel(QStringLiteral("до")),0,3);
    filters->addWidget(ids_,1,0); filters->addWidget(filterType_,1,1); filters->addWidget(minCount_,1,2); filters->addWidget(maxCount_,1,3);
    auto *apply=new QPushButton(QStringLiteral("Применить")); apply->setObjectName("applyFilter");
    auto *reset=new QPushButton(QStringLiteral("Сбросить")); reset->setObjectName("resetFilter"); filters->addWidget(apply,1,4); filters->addWidget(reset,1,5);
    connect(apply,&QPushButton::clicked,this,&MainWindow::applyFilter); connect(ids_,&QLineEdit::returnPressed,this,&MainWindow::applyFilter);
    connect(reset,&QPushButton::clicked,this,[this]{ids_->clear();filterType_->setCurrentIndex(0);minCount_->setValue(0);maxCount_->setValue(0);applyFilter();});
    filterError_=new QLabel; filterError_->setObjectName("filterError"); filterError_->setStyleSheet("color:#b33333"); filterError_->setWordWrap(true); filterError_->hide();
    filters->addWidget(filterError_,2,0,1,6); bottomLayout->addWidget(filterGroup);
    model_=new QSqlTableModel(this,db_.connection()); model_->setTable("shape_overview"); model_->setSort(0,Qt::AscendingOrder);
    const QStringList headers={QStringLiteral("Номер"),QStringLiteral("Тип фигуры"),QStringLiteral("Ширина"),QStringLiteral("Высота"),QStringLiteral("Сторон"),QStringLiteral("Связи с №"),QStringLiteral("Всего этого типа"),"type"};
    for(int i=0;i<headers.size();++i) model_->setHeaderData(i,Qt::Horizontal,headers[i]);
    table_=new QTableView; table_->setObjectName("shapeTable"); table_->setModel(model_); table_->hideColumn(7);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers); table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::ExtendedSelection); table_->setAlternatingRowColors(true);
    table_->verticalHeader()->hide(); table_->verticalHeader()->setDefaultSectionSize(38);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(5,QHeaderView::Stretch); table_->setItemDelegateForColumn(6,new CountDelegate(table_));
    bottomLayout->addWidget(table_,1); vertical->addWidget(bottom); vertical->setSizes({400,300}); setCentralWidget(central);
    connect(scene_,&QGraphicsScene::selectionChanged,this,&MainWindow::sceneSelectionChanged);
    connect(table_->selectionModel(),&QItemSelectionModel::selectionChanged,this,[this]{tableSelectionChanged();});
    auto *del=new QShortcut(QKeySequence::Delete,this); connect(del,&QShortcut::activated,this,[this]{if(!ids_->hasFocus() && !minCount_->hasFocus() && !maxCount_->hasFocus()) removeShapes();});
    auto *fit=new QAction(QStringLiteral("Показать все фигуры"),this); fit->setShortcut(QKeySequence("Ctrl+0"));
    connect(fit,&QAction::triggered,this,[this]{if(!items_.isEmpty())view_->fitInView(scene_->itemsBoundingRect().adjusted(-50,-50,50,50),Qt::KeepAspectRatio);});
    menuBar()->addMenu(QStringLiteral("Вид"))->addAction(fit);
    auto *path=new QLabel(QStringLiteral("SQLite: ")+db_.connection().databaseName()); path->setTextInteractionFlags(Qt::TextSelectableByMouse); statusBar()->addWidget(path,1);
    setStyleSheet("QMainWindow{background:#ffffff} QGroupBox{font-weight:600;border:1px solid #dce2eb;border-radius:8px;margin-top:12px;padding:12px 8px 8px} QGroupBox::title{subcontrol-origin:margin;left:12px} QPushButton{padding:7px 10px} QLineEdit,QSpinBox,QComboBox{min-height:26px} QTableView{border:1px solid #dce2eb;gridline-color:#e8ecf2;selection-background-color:#dae7ff;selection-color:#172b4d} QGraphicsView{border:1px solid #dce2eb;border-radius:8px} QLabel#hint,QLabel#summary{color:#637087}");
}
void MainWindow::refreshModel() {
    if(!model_->select()) throw std::runtime_error(model_->lastError().text().toStdString());
    while(model_->canFetchMore()) model_->fetchMore();
    summary_->setText(QStringLiteral("Фигур: %1   ·   Связей: %2   ·   Строк в таблице: %3").arg(items_.size()).arg(db_.edges().size()).arg(model_->rowCount()));
}
void MainWindow::reload() {
    QScopedValueRollback<bool> lock(syncing_,true);
    // Удаляем ребра прежде фигур: ребро содержит указатели на свои концы.
    for(auto *item:scene_->items()) if(auto *edge=dynamic_cast<EdgeItem*>(item)) delete edge;
    scene_->clear(); items_.clear();
    for(const auto &record:db_.shapes()) {
        auto *item=createShapeItem(record); scene_->addItem(item); items_.insert(record.id,item);
        connect(item,&ShapeItem::moveFinished,this,[this,item](qint64 id,QPointF position){
            try { db_.moveShape(id,position); }
            catch(const std::exception &e) { for(const auto &r:db_.shapes())if(r.id==id)item->setPos(r.position); showError(e); }
        });
    }
    for(const auto &edge:db_.edges()) if(items_.contains(edge.first)&&items_.contains(edge.second)) scene_->addItem(new EdgeItem(items_[edge.first],items_[edge.second]));
    refreshModel(); selection_->setText(QStringLiteral("Выбрано: 0")); link_->setEnabled(false); remove_->setEnabled(false);
}
QVector<qint64> MainWindow::selectedIds() const {
    QVector<qint64> result;
    for(auto *item:scene_->selectedItems())if(auto *shape=dynamic_cast<ShapeItem*>(item)) result.push_back(shape->id());
    return result;
}
void MainWindow::sceneSelectionChanged() {
    if(syncing_)return; QScopedValueRollback<bool> lock(syncing_,true);
    const auto ids=selectedIds(); table_->clearSelection();
    for(int row=0;row<model_->rowCount();++row)if(ids.contains(model_->index(row,0).data().toLongLong()))
        table_->selectionModel()->select(model_->index(row,0),QItemSelectionModel::Select|QItemSelectionModel::Rows);
    selection_->setText(QStringLiteral("Выбрано: %1").arg(ids.size())); link_->setEnabled(ids.size()==2); remove_->setEnabled(!ids.isEmpty());
}
void MainWindow::tableSelectionChanged() {
    if(syncing_)return;
    {
        QScopedValueRollback<bool> lock(syncing_,true); scene_->clearSelection();
        for(const auto &index:table_->selectionModel()->selectedRows()) {
            auto *item=items_.value(model_->index(index.row(),0).data().toLongLong()); if(item)item->setSelected(true);
        }
    }
    sceneSelectionChanged();
}
void MainWindow::addShape() {
    try {
        auto pos=view_->mapToScene(view_->viewport()->rect().center())-QPointF(width_->value()/2,height_->value()/2);
        int offset=items_.size()%5; pos+=QPointF(offset*25,offset*18);
        auto id=db_.addShape(static_cast<ShapeType>(shapeType_->currentData().toInt()),width_->value(),height_->value(),sides_->value(),pos);
        reload(); items_[id]->setSelected(true); view_->ensureVisible(items_[id]);
        statusBar()->showMessage(QStringLiteral("Фигура #%1 сохранена").arg(id),4000);
    } catch(const std::exception &e){showError(e);}
}
void MainWindow::linkShapes() {
    const auto ids=selectedIds(); if(ids.size()!=2)return;
    try { db_.addEdge(ids[0],ids[1]); reload(); for(auto id:ids)items_[id]->setSelected(true); }
    catch(const std::exception &e){showError(e);}
}
void MainWindow::removeShapes() {
    const auto ids=selectedIds(); if(ids.isEmpty())return;
    if(QMessageBox::question(this,QStringLiteral("Удаление фигур"),QStringLiteral("Удалить выбранные фигуры (%1) и их связи из базы?").arg(ids.size()))!=QMessageBox::Yes)return;
    try { db_.removeShapes(ids); reload(); } catch(const std::exception &e){showError(e);}
}
void MainWindow::applyFilter() {
    try {
        auto filter=makeFilter(ids_->text(),filterType_->currentData().toInt(),minCount_->value(),maxCount_->value());
        {
            QScopedValueRollback<bool> lock(syncing_,true); model_->setFilter(filter); refreshModel();
        }
        sceneSelectionChanged(); filterError_->clear(); filterError_->hide();
    } catch(const std::exception &e){filterError_->setText(QString::fromUtf8(e.what()));filterError_->show();}
}
void MainWindow::showError(const std::exception &e) { QMessageBox::warning(this,QStringLiteral("Не удалось выполнить действие"),QString::fromUtf8(e.what())); }
void MainWindow::seedDemo() {
    if(!db_.shapes().isEmpty())return;
    QVector<qint64> ids;
    for(int i=0;i<6;++i) ids << db_.addShape(static_cast<ShapeType>(i%3),i%3==1?130:100,80,i%3==2?6:5,{100.0+(i%3)*230,80.0+(i/3)*180});
    db_.addEdge(ids[0],ids[1]); db_.addEdge(ids[1],ids[2]); db_.addEdge(ids[0],ids[3]); db_.addEdge(ids[2],ids[5]); db_.addEdge(ids[3],ids[4]);
    reload(); view_->fitInView(scene_->itemsBoundingRect().adjusted(-70,-50,70,50),Qt::KeepAspectRatio);
}
