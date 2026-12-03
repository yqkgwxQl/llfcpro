#ifndef CTRALPHAANDBLURWID_H
#define CTRALPHAANDBLURWID_H

#include <QWidget>

namespace Ui {
class CtrAlphaAndBlurWid;
}

class CtrAlphaAndBlurWid : public QWidget
{
    Q_OBJECT

public:
    explicit CtrAlphaAndBlurWid(QWidget *parent = nullptr);
    ~CtrAlphaAndBlurWid();
    void setInfo(QString icon_path, QString description, QSize = QSize());
protected:
    virtual void paintEvent(QPaintEvent *e)override;
private:
    Ui::CtrAlphaAndBlurWid *ui;
};

#endif // CTRALPHAANDBLURWID_H
