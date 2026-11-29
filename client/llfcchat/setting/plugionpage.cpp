#include "plugionpage.h"
#include "ui_plugionpage.h"

PlugionPage::PlugionPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PlugionPage)
{
    ui->setupUi(this);
}

PlugionPage::~PlugionPage()
{
    delete ui;
}
