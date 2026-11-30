#include "sidebaritem.h"
#include "ui_sidebaritem.h"

SideBarItem::SideBarItem(QWidget *parent)
    : QWidget(parent), _cur_state(ClickLbState::Normal), _normal(""), _normal_hover(""), _normal_press(""),
    _select(""), _select_hover(""), _select_press(""), ui(new Ui::SideBarItem){
    ui->setupUi(this);
}

SideBarItem::~SideBarItem()
{
    delete ui;
}

void SideBarItem::setIcon(QString& icon_path){
    // 加载图片
    QPixmap pixmap(icon_path);
    ui->icon_lb->setPixmap(
        pixmap.scaled(                  //①先缩放
            ui->icon_lb->size(),       //缩放到Label的大小
            Qt::KeepAspectRatio,     //保持宽高比
            Qt::SmoothTransformation //平滑缩放
        ));
    ui->icon_lb->setScaledContents(true); // 告诉 Label："当 Label 的大小变化时，自动调整图片填满"
}

void SideBarItem::setDescription(QString& description){
    ui->describe_lb->setText(description);
}

void SideBarItem::setState(QString normal, QString normal_hover, QString normal_press,
              QString select, QString select_hover, QString select_press){
    _normal = normal;
    _normal_hover = normal_hover;
    _normal_press = normal_press;
    _select = select;
    _select_hover = select_hover;
    _select_press = select_press;
}

void SideBarItem::mousePressEvent(QMouseEvent *event){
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

void SideBarItem::mouseReleaseEvent(QMouseEvent *event){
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

void SideBarItem::enterEvent(QEnterEvent *event){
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

void SideBarItem::leaveEvent(QEvent *event){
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
