#ifndef SLIDERWID_H
#define SLIDERWID_H

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QSpinBox>

namespace Ui {
class SliderWid;
}

class SliderWid : public QWidget
{
    Q_OBJECT

public:
    explicit SliderWid(QWidget *parent = nullptr);
    ~SliderWid();
    void setText(QString text);
    void bindSliderValue(int range_min, int range_max, int cur_value, const QString suffix);
signals:
    void sig_value_changed(int value);
private:
    Ui::SliderWid *ui;
};

#endif // SLIDERWID_H
