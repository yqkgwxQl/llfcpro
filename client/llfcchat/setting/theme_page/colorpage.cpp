#include "colorpage.h"
#include "ui_colorpage.h"

ColorPage::ColorPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ColorPage)
{
    ui->setupUi(this);
}

ColorPage::~ColorPage()
{
    delete ui;
}
