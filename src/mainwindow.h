#pragma once
#include "database.h"
#include <QMainWindow>
#include <QHash>
class ShapeItem;
class QGraphicsScene;
class QGraphicsView;
class QSqlTableModel;
class QTableView;
class QComboBox;
class QSpinBox;
class QLineEdit;
class QLabel;
class QPushButton;
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Database &database);
    void seedDemo();
private:
    Database &db_;
    QGraphicsScene *scene_;
    QGraphicsView *view_;
    QSqlTableModel *model_;
    QTableView *table_;
    QComboBox *shapeType_, *filterType_;
    QSpinBox *width_, *height_, *sides_, *minCount_, *maxCount_;
    QLineEdit *ids_;
    QLabel *summary_, *selection_, *filterError_;
    QPushButton *link_, *remove_;
    QHash<qint64,ShapeItem*> items_;
    bool syncing_=false;
    void buildUi();
    void reload();
    void refreshModel();
    void sceneSelectionChanged();
    void tableSelectionChanged();
    void addShape();
    void linkShapes();
    void removeShapes();
    void applyFilter();
    QVector<qint64> selectedIds() const;
    void showError(const std::exception &error);
};
