#ifndef SIDEBARITEM_H
#define SIDEBARITEM_H

#include <QWidget>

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
private:
    Ui::SideBarItem *ui;
};

#endif // SIDEBARITEM_H
