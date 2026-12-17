#pragma once
#include "database.h"
#include <QGraphicsObject>
#include <QGraphicsLineItem>
#include <QPainterPath>

QColor shapeColor(ShapeType type);
QPainterPath shapePath(ShapeType type, QRectF rect, int sides = 5);
class ShapeItem : public QGraphicsObject {
    Q_OBJECT
public:
    explicit ShapeItem(const ShapeRecord &record);
    qint64 id() const { return record_.id; }
    QRectF boundingRect() const override;
    QPainterPath shape() const override { return outline(); }
    void paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) override;
    virtual QPainterPath outline() const = 0;
signals:
    void positionChanged();
    void moveFinished(qint64 id, QPointF position);
protected:
    ShapeRecord record_;
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
};
class EllipseItem final : public ShapeItem {
public: using ShapeItem::ShapeItem;
    QPainterPath outline() const override;
};
class RectangleItem final : public ShapeItem {
public: using ShapeItem::ShapeItem;
    QPainterPath outline() const override;
};
class PolygonItem final : public ShapeItem {
public: using ShapeItem::ShapeItem;
    QPainterPath outline() const override;
};
ShapeItem *createShapeItem(const ShapeRecord &record);
class EdgeItem final : public QObject, public QGraphicsLineItem {
public:
    EdgeItem(ShapeItem *first, ShapeItem *second);
private:
    void updateLine();
    ShapeItem *first_, *second_;
};
