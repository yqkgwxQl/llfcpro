#include "backgroundpage.h"
#include "ui_backgroundpage.h"
#include "general/icontextcard.h"
#include "theme/ThemeManager.h"
#include <QScrollBar>

BackgroundPage::BackgroundPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::BackgroundPage){
    ui->setupUi(this);

    ui->scrollArea->viewport()->setAutoFillBackground(false);
    if (ui->scrollArea->widget())
        ui->scrollArea->widget()->setAutoFillBackground(false);
    ui->scrollArea->horizontalScrollBar()->setHidden(true);
    ui->scrollArea->verticalScrollBar()->setHidden(true);
    //这里不用写：因为qss里已经设置为: border: none
    // ui->scrollArea->setFrameShape(QFrame::NoFrame);

    QPixmap pm(ThemeManager::GetInstance()->wallpaperPath());
    ui->preview_wallpaper_wid->setImage(pm);
    _entries = {
                { QString(":/res/global/upload.png"), QString(tr("选择图片")), ui->select_img_wid_4},
                { QString(":/res/global/remove.png"), QString(tr("移除背景")), ui->remove_img_wid_4},
            };

    for(const auto& entry : _entries){
        entry._item->setInfo(entry._iconPath, entry._description);
        entry._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
    }
}

BackgroundPage::~BackgroundPage()
{
    delete ui;
}
