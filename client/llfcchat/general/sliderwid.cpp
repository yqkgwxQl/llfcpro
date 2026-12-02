#include "sliderwid.h"
#include "ui_sliderwid.h"

SliderWid::SliderWid(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SliderWid)
{
    ui->setupUi(this);
}

SliderWid::~SliderWid()
{
    delete ui;
}
