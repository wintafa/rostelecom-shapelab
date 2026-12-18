#pragma once
#include <QSqlDatabase>
#include <QPointF>
#include <QVector>
#include <stdexcept>

enum class ShapeType { Ellipse = 0, Rectangle = 1, Polygon = 2 };
QString typeName(ShapeType type);
struct ShapeRecord {
    qint64 id;
    ShapeType type;
    double width, height;
    int sides;
    QPointF position;
};
struct EdgeRecord { qint64 first, second; };
class Database {
public:
    explicit Database(const QString &path);
    ~Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    QSqlDatabase connection() const { return db_; }
    QVector<ShapeRecord> shapes() const;
    QVector<EdgeRecord> edges() const;
    qint64 addShape(ShapeType type, double width, double height, int sides, QPointF pos);
    void moveShape(qint64 id, QPointF pos);
    void addEdge(qint64 first, qint64 second);
    void removeShapes(const QVector<qint64> &ids);
private:
    QString connectionName_;
    QSqlDatabase db_;
    void execute(const QString &sql) const;
};
