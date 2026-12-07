#include "ctr2opacityandblurwid.h"
#include "ui_ctr2opacityandblurwid.h"
#include <QStyleOption>
#include <QPainter>
#include <theme/ThemeManager.h>
#include "global.h"
#include "general/sliderwid.h"

Ctr2OpacityAndBlurWid::Ctr2OpacityAndBlurWid(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Ctr2OpacityAndBlurWid)
{
    ui->setupUi(this);
}

Ctr2OpacityAndBlurWid::~Ctr2OpacityAndBlurWid(){
    delete ui;
}


void Ctr2OpacityAndBlurWid::setInfo(QString icon_path, QString description, QSize size){
    ui->icon_wid_2->setInfo(icon_path, description, size);
}

void Ctr2OpacityAndBlurWid::setSliderValue(QString surface_key, int alpha_value, int blur_value, int panel_alpha_value){
    auto theme_mgr = ThemeManager::GetInstance();
    ui->alpha_wid_2->bindSliderValue(mine_slider_default::alpha_min_, mine_slider_default::alpha_max_, alpha_value, "%");
    connect(ui->alpha_wid_2, &SliderWid::sig_value_changed, this, [this, surface_key, theme_mgr](int v){
        theme_mgr->setSurfaceWpOpacity(surface_key, v / 100.0);
        ui->alpha_lb_2->setText(QString::number(v));
    });
    ui->blur_wid_2->bindSliderValue(mine_slider_default::blur_min_, mine_slider_default::blur_max_, blur_value, "px");
    connect(ui->blur_wid_2, &SliderWid::sig_value_changed, this, [surface_key, theme_mgr](int v){
        theme_mgr->setSurfaceBlur(surface_key, v);
    });
    ui->panel_alpha_wid->bindSliderValue(mine_slider_default::panel_min, mine_slider_default::panel_max, panel_alpha_value, "%");
    connect(ui->panel_alpha_wid, &SliderWid::sig_value_changed, this, [surface_key, theme_mgr](int v){
        theme_mgr->setSurfacePanelOpacity(surface_key, v / 100.0);
    });
    ui->alpha_wid_2->setText(tr("区域壁纸不透明度"));
    ui->blur_wid_2->setText(tr("模糊度"));
    ui->panel_alpha_wid->setText(tr("相对主区域的不透明度"));
    ui->alpha_lb_2->setText(QString::number(alpha_value));
}

void Ctr2OpacityAndBlurWid::paintEvent(QPaintEvent *e){
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);   // 让 QSS 生效
    QWidget::paintEvent(e);
}