#ifndef SIDEBARITEM_H
#define SIDEBARITEM_H

#include <QWidget>
#include "global.h"

namespace Ui {
class SideBarItem;
}


class SideBarItem : public QWidget
{
    Q_OBJECT

public:
    explicit SideBarItem(QWidget *parent = nullptr);
    ~SideBarItem();
    void setIcon(QString& icon_path);
    void setDescription(QString& description);
    void setState(QString normal = "", QString normal_hover = "", QString normal_press = "",
        QString select = "", QString select_hover = "", QString select_press = "");
    ClickLbState curState()const{return _cur_state;};
signals:
    void clicked();
protected:
    virtual void mousePressEvent(QMouseEvent *event)override;
    virtual void mouseReleaseEvent(QMouseEvent *event)override;
    virtual void enterEvent(QEnterEvent *event)override;
    virtual void leaveEvent(QEvent *event)override;
private:
    ClickLbState _cur_state;
    QString _normal;
    QString _normal_hover;
    QString _normal_press;
    QString _select;
    QString _select_hover;
    QString _select_press;

    Ui::SideBarItem *ui;
};

#endif // SIDEBARITEM_H
