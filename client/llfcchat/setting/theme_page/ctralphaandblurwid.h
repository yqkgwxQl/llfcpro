#ifndef CTRALPHAANDBLURWID_H
#define CTRALPHAANDBLURWID_H

#include <QWidget>

namespace Ui {
class CtrAlphaAndBlurWid;
}

enum mine_default{
    alpha_min_ = 0,
    alpha_max_ = 100,
    blur_min_ = 0,
    blur_max_ = 40,
};
class CtrAlphaAndBlurWid : public QWidget
{
    Q_OBJECT

public:
    explicit CtrAlphaAndBlurWid(QWidget *parent = nullptr);
    ~CtrAlphaAndBlurWid();
    void setInfo(QString icon_path, QString description, QSize = QSize());
    void setSliderValue(QString surface_key, int alpha_value, int blur_value);
protected:
    virtual void paintEvent(QPaintEvent *e)override;
private:
    Ui::CtrAlphaAndBlurWid *ui;
};

#endif // CTRALPHAANDBLURWID_H
