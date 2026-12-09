#include "colorpage.h"
#include "ui_colorpage.h"

ColorPage::ColorPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ColorPage)
{
    ui->setupUi(this);
    ui->color_orb_wid_2->setColor(QColor("#4B4C3D"));
}

ColorPage::~ColorPage()
{
    delete ui;
}
