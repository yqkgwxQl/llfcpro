#ifndef CLICKABLEWIDGET_H
#define CLICKABLEWIDGET_H

#include <QObject>
#include <QWidget>
#include "global.h"

class ClickableWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ClickableWidget(QWidget *parent = nullptr);
    void setState(QString normal = "", QString normal_hover = "", QString normal_press = "",
                  QString select = "", QString select_hover = "", QString select_press = "");
    ClickLbState curState()const{return _cur_state;};
    void setSelected(bool is_select);
signals:
    void clicked();
protected:
    virtual void mousePressEvent(QMouseEvent *event)override;
    virtual void mouseReleaseEvent(QMouseEvent *event)override;
    virtual void enterEvent(QEnterEvent *event)override;
    virtual void leaveEvent(QEvent *event)override;
    virtual void paintEvent(QPaintEvent *event)override;
private:
    ClickLbState _cur_state;
    QString _normal;
    QString _normal_hover;
    QString _normal_press;
    QString _select;
    QString _select_hover;
    QString _select_press;
};

#endif // CLICKABLEWIDGET_H
