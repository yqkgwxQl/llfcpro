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

void IconText2Card::setInfo(QString icon_path, QString text, QString sub_text, QSize icon_size){
    setIcon(icon_path, icon_size);
    setText(text);
    setSubText(sub_text);
}

void IconText2Card::setIcon(QString icon_path, QSize icon_size){
    const QSize target_size = icon_size.isValid() ? icon_size : ui->icon_lb->size();
    if(target_size.isEmpty())
        return;
    QPixmap pm(icon_path);
    if(pm.isNull())
        return;

    const qreal dpr = devicePixelRatioF();
    pm = pm.scaled(target_size * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);

    ui->icon_lb->setScaledContents(false);
    ui->icon_lb->setPixmap(pm);

    if(icon_size.isValid())     // 不光图片pixmap变了，对应的组件ui->icon_lb也需要变
        ui->icon_lb->setFixedSize(icon_size);
}

void IconText2Card::setText(QString text){
    ui->text_lb->setText(text);
}

void IconText2Card::setSubText(QString sub_text){
    ui->sub_text_lb->setText(sub_text);
}
