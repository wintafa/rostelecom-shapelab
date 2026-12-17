#include "graphics.h"
#include <QPainter>
#include <QCursor>
#include <QGraphicsSceneMouseEvent>
#include <cmath>

QColor shapeColor(ShapeType type) {
    switch(type) {
    case ShapeType::Ellipse: return QColor("#3878dc");
    case ShapeType::Rectangle: return QColor("#168574");
    case ShapeType::Polygon: return QColor("#a468cf");
    }
    return Qt::gray;
}
QPainterPath shapePath(ShapeType type, QRectF rect, int sides) {
    QPainterPath p;
    if (type==ShapeType::Ellipse) p.addEllipse(rect);
    else if (type==ShapeType::Rectangle) p.addRect(rect);
    else {
        constexpr double pi=3.14159265358979323846;
        for (int i=0;i<sides;++i) {
            double a=2*pi*i/sides-pi/2;
            QPointF point=rect.center()+QPointF(rect.width()/2*std::cos(a),rect.height()/2*std::sin(a));
            if (i==0) p.moveTo(point); else p.lineTo(point);
        }
        p.closeSubpath();
    }
    return p;
}
ShapeItem::ShapeItem(const ShapeRecord &record) : record_(record) {
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
    setCursor(Qt::OpenHandCursor); setPos(record.position); setZValue(1);
    setToolTip(QString("#%1 · %2 · %3 × %4").arg(record.id).arg(typeName(record.type)).arg(record.width).arg(record.height));
}
QRectF ShapeItem::boundingRect() const { return QRectF(0,0,record_.width,record_.height).adjusted(-4,-4,4,4); }
void ShapeItem::paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *) {
    p->setRenderHint(QPainter::Antialiasing);
    QColor color=shapeColor(record_.type), fill=color; fill.setAlpha(35);
    p->setBrush(fill); p->setPen(QPen(isSelected()?QColor("#172b4d"):color,isSelected()?3:2));
    p->drawPath(outline());
    p->setPen(QColor("#172b4d")); QFont font=p->font(); font.setBold(true); p->setFont(font);
    p->drawText(QRectF(0,0,record_.width,record_.height),Qt::AlignCenter,QString("#%1").arg(id()));
}
QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value) {
    if (change==ItemPositionHasChanged) emit positionChanged();
    if (change==ItemSelectedHasChanged) update();
    return QGraphicsObject::itemChange(change,value);
}
void ShapeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event) {
    QGraphicsObject::mouseReleaseEvent(event);
    emit moveFinished(id(),pos());
}
QPainterPath EllipseItem::outline() const { return shapePath(ShapeType::Ellipse,{0,0,record_.width,record_.height}); }
QPainterPath RectangleItem::outline() const { return shapePath(ShapeType::Rectangle,{0,0,record_.width,record_.height}); }
QPainterPath PolygonItem::outline() const { return shapePath(ShapeType::Polygon,{0,0,record_.width,record_.height},record_.sides); }
ShapeItem *createShapeItem(const ShapeRecord &record) {
    switch(record.type) {
    case ShapeType::Ellipse: return new EllipseItem(record);
    case ShapeType::Rectangle: return new RectangleItem(record);
    case ShapeType::Polygon: return new PolygonItem(record);
    }
    return nullptr;
}
EdgeItem::EdgeItem(ShapeItem *first, ShapeItem *second) : first_(first),second_(second) {
    setPen(QPen(QColor("#8b98ad"),2)); setZValue(0);
    connect(first,&ShapeItem::positionChanged,this,[this]{updateLine();});
    connect(second,&ShapeItem::positionChanged,this,[this]{updateLine();});
    updateLine();
}
void EdgeItem::updateLine() {
    setLine(QLineF(first_->mapToScene(first_->boundingRect().center()),second_->mapToScene(second_->boundingRect().center())));
}
