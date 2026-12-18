#include "countdelegate.h"
#include "graphics.h"
#include <QApplication>
#include <QPainter>
void CountDelegate::paint(QPainter *p,const QStyleOptionViewItem &option,const QModelIndex &index) const {
    auto opt=option; initStyleOption(&opt,index); opt.text.clear();
    const auto *widget=option.widget;
    (widget?widget->style():QApplication::style())->drawControl(QStyle::CE_ItemViewItem,&opt,p,widget);
    int count=index.data().toInt();
    auto type=static_cast<ShapeType>(index.sibling(index.row(),7).data().toInt());
    p->save(); p->setClipRect(option.rect); p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(shapeColor(type),1.5)); auto fill=shapeColor(type); fill.setAlpha(45); p->setBrush(fill);
    int y=option.rect.center().y()-8;
    for (int i=0;i<iconCount(count);++i) p->drawPath(shapePath(type,{double(option.rect.x()+10+i*23),double(y),16,16}));
    p->setPen(option.state & QStyle::State_Selected ? option.palette.highlightedText().color() : option.palette.text().color());
    p->drawText(option.rect.adjusted(84,0,-6,0),Qt::AlignVCenter|Qt::AlignLeft,QString::number(count));
    p->restore();
}
