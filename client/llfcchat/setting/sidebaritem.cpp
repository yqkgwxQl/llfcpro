#include "sidebaritem.h"
#include "ui_sidebaritem.h"

SideBarItem::SideBarItem(QWidget *parent)
    : QWidget(parent), ui(new Ui::SideBarItem){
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
