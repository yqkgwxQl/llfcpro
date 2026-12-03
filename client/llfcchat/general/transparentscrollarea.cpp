#include "transparentscrollarea.h"
#include <QScrollBar>

TransparentScrollArea::TransparentScrollArea(QWidget* parent)
    :QScrollArea(parent){
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);//**QScrollArea 自动拉伸内部 widget**。视口空间足够大 → 把 widget 拉大填满视口，尽量不出现滚动条；
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setAutoFillBackground(false);
    viewport()->setAutoFillBackground(false);
    verticalScrollBar()->setVisible(false);
    setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);    //控制**QScrollArea 自己**会不会自动改大小  AdjustIgnored ————> 内容变大就正常出现滚动条
}


void TransparentScrollArea::showEvent(QShowEvent *event){
    if(auto* w = widget()){
        w->setAutoFillBackground(false);   //保证： scrollArea 自身 + viewport + content 这一层是透明的
    }
    QScrollArea::showEvent(event);
}

void TransparentScrollArea::enterEvent(QEnterEvent *event){
    verticalScrollBar()->setHidden(verticalScrollBar()->maximum() == 0);
    QScrollArea::enterEvent(event);
}

void TransparentScrollArea::leaveEvent(QEvent *event){
    verticalScrollBar()->setVisible(false);
    QScrollArea::leaveEvent(event);
}