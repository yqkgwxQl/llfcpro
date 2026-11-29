#include "generalpage.h"
#include "ui_generalpage.h"

GeneralPage::GeneralPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::GeneralPage)
{
    ui->setupUi(this);
}

GeneralPage::~GeneralPage()
{
    delete ui;
}
