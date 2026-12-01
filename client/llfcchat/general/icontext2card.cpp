#include "icontext2card.h"
#include "ui_icontext2card.h"

IconText2Card::IconText2Card(QWidget *parent)
    : ClickableWidget(parent)
    , ui(new Ui::IconText2Card)
{
    ui->setupUi(this);
}

IconText2Card::~IconText2Card()
{
    delete ui;
}

void IconText2Card::setInfo(QString icon_path, QString text, QString sub_text){
    setIcon(icon_path);
    setText(text);
    setSubText(sub_text);
}

void IconText2Card::setIcon(QString icon_path){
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

void IconText2Card::setText(QString text){
    ui->text_lb->setText(text);
}

void IconText2Card::setSubText(QString sub_text){
    ui->sub_text_lb->setText(sub_text);
}
