#include "settingbarlistitem.h"
#include "ui_settingbarlistitem.h"

SettingBarListItem::SettingBarListItem(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SettingBarListItem)
{
    ui->setupUi(this);
}

SettingBarListItem::~SettingBarListItem()
{
    delete ui;
}
