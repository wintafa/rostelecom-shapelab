#pragma once
#include <QStyledItemDelegate>
class CountDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    static int iconCount(int count) { return count<=0?0:count<=3?1:count<=10?2:3; }
    void paint(QPainter *,const QStyleOptionViewItem &,const QModelIndex &) const override;
    QSize sizeHint(const QStyleOptionViewItem &,const QModelIndex &) const override { return {145,38}; }
};
