#ifndef CTR2OPACITYANDBLURWID_H
#define CTR2OPACITYANDBLURWID_H

#include <QWidget>

namespace Ui {
class Ctr2OpacityAndBlurWid;
}

class Ctr2OpacityAndBlurWid : public QWidget
{
    Q_OBJECT

public:
    explicit Ctr2OpacityAndBlurWid(QWidget *parent = nullptr);
    ~Ctr2OpacityAndBlurWid();
    void setInfo(QString icon_path, QString description, QSize = QSize());
    void setSliderValue(QString surface_key, int alpha_value, int blur_value, int panel_alpha_value);
protected:
    virtual void paintEvent(QPaintEvent *e)override;
private:
    Ui::Ctr2OpacityAndBlurWid *ui;
};

#endif // CTR2OPACITYANDBLURWID_H
