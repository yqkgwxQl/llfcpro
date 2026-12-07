#include "ctralphaandblurwid.h"
#include "ui_ctralphaandblurwid.h"
#include <QStyleOption>
#include <QPainter>
#include "theme/ThemeManager.h"
#include "global.h"

CtrAlphaAndBlurWid::CtrAlphaAndBlurWid(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CtrAlphaAndBlurWid)
{
    ui->setupUi(this);
}

CtrAlphaAndBlurWid::~CtrAlphaAndBlurWid()
{
    delete ui;
}

void CtrAlphaAndBlurWid::setInfo(QString icon_path, QString description, QSize size){
    ui->icon_wid->setInfo(icon_path, description, size);
}

void CtrAlphaAndBlurWid::setSliderValue(QString surface_key, int alpha_value, int blur_value){
    auto theme_mgr = ThemeManager::GetInstance();
    ui->alpha_wid->bindSliderValue(mine_slider_default::alpha_min_, mine_slider_default::alpha_max_, alpha_value, "%");
    connect(ui->alpha_wid, &SliderWid::sig_value_changed, this, [this, surface_key, theme_mgr](int v){
        theme_mgr->setSurfaceWpOpacity(surface_key, v / 100.0);
        ui->alpha_lb->setText(QString::number(v));
    });
    ui->blur_wid->bindSliderValue(mine_slider_default::blur_min_, mine_slider_default::blur_max_, blur_value, "px");
    connect(ui->blur_wid, &SliderWid::sig_value_changed, this, [surface_key, theme_mgr](int v){
        theme_mgr->setSurfaceBlur(surface_key, v);
    });
    ui->alpha_wid->setText(tr("壁纸可见度"));
    ui->blur_wid->setText(tr("模糊度"));
    ui->alpha_lb->setText(QString::number(alpha_value));
}

void CtrAlphaAndBlurWid::paintEvent(QPaintEvent *e){
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);   // 让 QSS 生效
    QWidget::paintEvent(e);
}