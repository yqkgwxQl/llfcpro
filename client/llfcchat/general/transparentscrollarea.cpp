#include "transparentscrollarea.h"
#include <QScrollBar>

TransparentScrollArea::TransparentScrollArea(QWidget* parent)
    :QScrollArea(parent){

}


void TransparentScrollArea::showEvent(QShowEvent *event){
    if(auto* w = widget()){
        w->setAutoFillBackground(false);   //保证： scrollArea 自身 + viewport + content 这一层是透明的
    }
    QScrollArea::showEvent(event);
}

void TransparentScrollArea::enterEvent(QEnterEvent *event){
    verticalScrollBar()->setHidden(verticalScrollBar()->maximum() == 0);
}

void TransparentScrollArea::leaveEvent(QEvent *event){

}