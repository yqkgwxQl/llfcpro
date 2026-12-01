#include "pluginpage.h"
#include "ui_pluginpage.h"

PluginPage::PluginPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PluginPage)
{
    ui->setupUi(this);
}

PluginPage::~PluginPage()
{
    delete ui;
}
