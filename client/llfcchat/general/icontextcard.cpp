#include "icontextcard.h"
#include "ui_icontextcard.h"

IconTextCard::IconTextCard(QWidget *parent)
    : ClickableWidget(parent)
    , ui(new Ui::IconTextCard)
{
    ui->setupUi(this);
}

IconTextCard::~IconTextCard()
{
    delete ui;
}

void IconTextCard::setInfo(QString icon_path, QString text){
    setIcon(icon_path);
    setText(text);
}

void IconTextCard::setIcon(QString icon_path, QSize icon_size){
    const QSize target_size = icon_size.isValid() ? icon_size : ui->icon_lb->size();
    if(target_size.isEmpty())
        return;
    QPixmap pm(icon_path);
    if(pm.isNull())
        return;

    const qreal dpr = devicePixelRatioF();
    pm = pm.scaled(target_size * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pm.setDevicePixelRatio(dpr);

    ui->icon_lb->setScaledContents(false);      //不再二次拉伸
        /*
    false: 图片保持原始大小，不会跟着 QLabel 控件拉伸填满 label**
    true: 图片强行拉伸，填满整个 label（会压扁 / 拉长，比例崩坏）
        */
    ui->icon_lb->setPixmap(pm);

    if(icon_size.isValid())     // 不光图片pixmap变了，对应的组件ui->icon_lb也需要变
        ui->icon_lb->setFixedSize(icon_size);
    // // 加载图片
    // QPixmap pixmap(icon_path);
    // ui->icon_lb->setPixmap(
    //     pixmap.scaled(                  //①先缩放
    //         real_size,       //缩放到Label的大小
    //         Qt::KeepAspectRatio,     //保持宽高比
    //         Qt::SmoothTransformation //平滑缩放
    //         ));
    /*
    devicePixelRatio 是什么 ————> 1 个逻辑像素对应多少个物理像素。
        系统缩放  DPR
        100%	1.0
        125%	1.25
        150%	1.5
        200%	2.0

        图的 devicePixelRatio = 物理像素尺寸 / 逻辑尺寸
        逻辑尺寸  = 物理像素尺寸 / 图的 devicePixelRatio
        物理像素尺寸 = 逻辑尺寸 * 图的 devicePixelRatio
    */
    // ui->icon_lb->setScaledContents(true); // 告诉 Label："当 Label 的大小变化时，自动调整图片填满"
}

void IconTextCard::setText(QString text){
    ui->text_lb->setText(text);
}