#include "ctralphaandblurwid.h"
#include "ui_ctralphaandblurwid.h"
#include <QStyleOption>
#include <QPainter>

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

void CtrAlphaAndBlurWid::paintEvent(QPaintEvent *e){
    QStyleOption opt;
    opt.initFrom(this);
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);   // 让 QSS 生效
    QWidget::paintEvent(e);
}