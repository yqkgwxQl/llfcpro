#include "sliderwid.h"
#include "ui_sliderwid.h"
#include "theme/ThemeManager.h"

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

void SliderWid::setText(QString text){
    ui->text_lb->setText(text);
}

    //这个写的不错!!!!!!
void SliderWid::bindSliderValue(int range_min, int range_max, int cur_value, const QString suffix){
    auto theme_mgr = ThemeManager::GetInstance();

    ui->slider->setRange(range_min, range_max);
    ui->slider->setValue(cur_value);
    ui->spin_box->setRange(ui->slider->minimum(), ui->slider->maximum());
    auto update = [theme_mgr, this, suffix](int v){
        ui->percent_or_value_lb->setText(QString::number(v) + suffix);
        if(ui->spin_box->value() != v)
            ui->spin_box->setValue(v);
        emit sigValueChanged(v);
    };

    QObject::connect(ui->slider, &QSlider::valueChanged, this, update);
    QObject::connect(ui->spin_box, qOverload<int>(&QSpinBox::valueChanged), ui->slider, [theme_mgr, this, suffix](int v){
        ui->slider->setValue(v);
        emit sigValueChanged(v);
    });
    update(ui->slider->value());
}