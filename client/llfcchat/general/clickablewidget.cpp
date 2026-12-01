#include "clickablewidget.h"
#include <QStyleOption>
#include <QPainter>

ClickableWidget::ClickableWidget(QWidget *parent)
    : QWidget{parent}, _cur_state(ClickLbState::Normal), _normal(""), _normal_hover(""), _normal_press(""),
    _select(""), _select_hover(""), _select_press(""){

}

void ClickableWidget::setState(QString normal, QString normal_hover, QString normal_press,
                           QString select, QString select_hover, QString select_press){
    _normal = normal;
    _normal_hover = normal_hover;
    _normal_press = normal_press;
    _select = select;
    _select_hover = select_hover;
    _select_press = select_press;
    this->setProperty("state", _normal);
    repolish(this);
    update();
}

void ClickableWidget::setSelected(bool is_select){
    _cur_state = is_select ? ClickLbState::Selected : ClickLbState::Normal;
    setProperty("state", is_select ? _select : _normal);
    repolish(this);
    update();
}

void ClickableWidget::mousePressEvent(QMouseEvent *event){
    if(_cur_state == ClickLbState::Normal){
        _cur_state = ClickLbState::Selected;
        this->setProperty("state", _normal_press);
        repolish(this);
        update();
    }else{
        _cur_state = ClickLbState::Normal;
        this->setProperty("state", _select_press);
        repolish(this);
        update();
    }
}

void ClickableWidget::mouseReleaseEvent(QMouseEvent *event){
    if(_cur_state == ClickLbState::Normal){
        this->setProperty("state", _normal_hover);
        repolish(this);
        update();
    }else{
        this->setProperty("state", _select_hover);
        repolish(this);
        update();
        emit clicked();
    }
}

void ClickableWidget::enterEvent(QEnterEvent *event){
    if(_cur_state == ClickLbState::Normal){
        this->setProperty("state", _normal_hover);
        repolish(this);
        update();
    }else{
        this->setProperty("state", _select_hover);
        repolish(this);
        update();
    }
}

void ClickableWidget::leaveEvent(QEvent *event){
    if(_cur_state == ClickLbState::Normal){
        this->setProperty("state", _normal);
        repolish(this);
        update();
    }else{
        this->setProperty("state", _select);
        repolish(this);
        update();
    }
}

void ClickableWidget::paintEvent(QPaintEvent *event){
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}