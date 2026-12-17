#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <cmath>
#include <algorithm>

namespace {
[[noreturn]] void fail(const QString &message) { throw std::runtime_error(message.toStdString()); }
void run(QSqlQuery &q) { if (!q.exec()) fail(q.lastError().text()); }
}
QString typeName(ShapeType type) {
    switch (type) {
    case ShapeType::Ellipse: return QStringLiteral("Эллипс");
    case ShapeType::Rectangle: return QStringLiteral("Прямоугольник");
    case ShapeType::Polygon: return QStringLiteral("Многоугольник");
    }
    return {};
}
Database::Database(const QString &path) : connectionName_(QUuid::createUuid().toString()) {
    db_ = QSqlDatabase::addDatabase("QSQLITE", connectionName_);
    db_.setDatabaseName(path);
    try {
        if (!db_.open()) fail(db_.lastError().text());
        execute("PRAGMA foreign_keys = ON");
        execute("PRAGMA busy_timeout = 3000");
        execute("CREATE TABLE IF NOT EXISTS shapes ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT, type INTEGER NOT NULL CHECK(type BETWEEN 0 AND 2),"
                "width REAL NOT NULL CHECK(width BETWEEN 20 AND 400),"
                "height REAL NOT NULL CHECK(height BETWEEN 20 AND 400),"
                "sides INTEGER NOT NULL CHECK(sides BETWEEN 3 AND 12),"
                "x REAL NOT NULL, y REAL NOT NULL, type_count INTEGER NOT NULL DEFAULT 1)");
        execute("CREATE TABLE IF NOT EXISTS edges ("
                "first_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
                "second_id INTEGER NOT NULL REFERENCES shapes(id) ON DELETE CASCADE,"
                "PRIMARY KEY(first_id, second_id), CHECK(first_id < second_id))");
        execute("CREATE INDEX IF NOT EXISTS shapes_type_idx ON shapes(type)");
        execute("CREATE INDEX IF NOT EXISTS edges_second_idx ON edges(second_id)");
        execute("CREATE TRIGGER IF NOT EXISTS shapes_insert_count AFTER INSERT ON shapes BEGIN "
                "UPDATE shapes SET type_count=(SELECT COUNT(*) FROM shapes WHERE type=NEW.type) WHERE type=NEW.type; END");
        execute("CREATE TRIGGER IF NOT EXISTS shapes_delete_count AFTER DELETE ON shapes BEGIN "
                "UPDATE shapes SET type_count=(SELECT COUNT(*) FROM shapes WHERE type=OLD.type) WHERE type=OLD.type; END");
        execute("CREATE VIEW IF NOT EXISTS shape_overview AS SELECT s.id, "
                "CASE s.type WHEN 0 THEN 'Эллипс' WHEN 1 THEN 'Прямоугольник' ELSE 'Многоугольник' END AS shape_name, "
                "s.width, s.height, s.sides, "
                "COALESCE((SELECT group_concat(peer, ', ') FROM ("
                "SELECT second_id AS peer FROM edges WHERE first_id=s.id UNION ALL "
                "SELECT first_id AS peer FROM edges WHERE second_id=s.id ORDER BY peer)), '') AS links, "
                "s.type_count, s.type FROM shapes s");
    } catch (...) {
        db_.close(); db_ = QSqlDatabase(); QSqlDatabase::removeDatabase(connectionName_); throw;
    }
}
Database::~Database() {
    db_.close(); db_ = QSqlDatabase(); QSqlDatabase::removeDatabase(connectionName_);
}
void Database::execute(const QString &sql) const {
    QSqlQuery q(db_); if (!q.exec(sql)) fail(q.lastError().text());
}
QVector<ShapeRecord> Database::shapes() const {
    QSqlQuery q(db_); if (!q.exec("SELECT id,type,width,height,sides,x,y FROM shapes ORDER BY id")) fail(q.lastError().text());
    QVector<ShapeRecord> result;
    while (q.next()) result.push_back({q.value(0).toLongLong(), static_cast<ShapeType>(q.value(1).toInt()),
        q.value(2).toDouble(), q.value(3).toDouble(), q.value(4).toInt(), {q.value(5).toDouble(),q.value(6).toDouble()}});
    return result;
}
QVector<EdgeRecord> Database::edges() const {
    QSqlQuery q(db_); if (!q.exec("SELECT first_id,second_id FROM edges ORDER BY first_id,second_id")) fail(q.lastError().text());
    QVector<EdgeRecord> result;
    while (q.next()) result.push_back({q.value(0).toLongLong(), q.value(1).toLongLong()});
    return result;
}
qint64 Database::addShape(ShapeType type, double width, double height, int sides, QPointF pos) {
    if (!std::isfinite(width) || !std::isfinite(height) || !std::isfinite(pos.x()) || !std::isfinite(pos.y()))
        fail(QStringLiteral("Размеры и координаты должны быть конечными числами."));
    QSqlQuery q(db_);
    q.prepare("INSERT INTO shapes(type,width,height,sides,x,y) VALUES(?,?,?,?,?,?)");
    q.addBindValue(static_cast<int>(type)); q.addBindValue(width); q.addBindValue(height);
    q.addBindValue(sides); q.addBindValue(pos.x()); q.addBindValue(pos.y()); run(q);
    return q.lastInsertId().toLongLong();
}
void Database::moveShape(qint64 id, QPointF pos) {
    if (!std::isfinite(pos.x()) || !std::isfinite(pos.y())) fail(QStringLiteral("Недопустимые координаты."));
    QSqlQuery q(db_); q.prepare("UPDATE shapes SET x=?,y=? WHERE id=?");
    q.addBindValue(pos.x()); q.addBindValue(pos.y()); q.addBindValue(id); run(q);
}
void Database::addEdge(qint64 first, qint64 second) {
    if (first == second) fail(QStringLiteral("Выберите две разные фигуры."));
    if (first > second) std::swap(first, second);
    QSqlQuery q(db_); q.prepare("INSERT INTO edges(first_id,second_id) VALUES(?,?)");
    q.addBindValue(first); q.addBindValue(second);
    if (!q.exec()) fail(QStringLiteral("Связь уже существует или фигуры отсутствуют.\n") + q.lastError().text());
}
void Database::removeShapes(const QVector<qint64> &ids) {
    if (!db_.transaction()) fail(db_.lastError().text());
    try {
        QSqlQuery q(db_); q.prepare("DELETE FROM shapes WHERE id=?");
        for (auto id : ids) { q.bindValue(0,id); run(q); }
        if (!db_.commit()) fail(db_.lastError().text());
    } catch (...) { db_.rollback(); throw; }
}
