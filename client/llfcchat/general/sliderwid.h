#ifndef SLIDERWID_H
#define SLIDERWID_H

#include <QWidget>

namespace Ui {
class SliderWid;
}

class SliderWid : public QWidget
{
    Q_OBJECT

public:
    explicit SliderWid(QWidget *parent = nullptr);
    ~SliderWid();

private:
    Ui::SliderWid *ui;
};

#endif // SLIDERWID_H
