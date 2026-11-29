#ifndef SETTINGBARLISTITEM_H
#define SETTINGBARLISTITEM_H

#include <QWidget>

namespace Ui {
class SettingBarListItem;
}

class SettingBarListItem : public QWidget
{
    Q_OBJECT

public:
    explicit SettingBarListItem(QWidget *parent = nullptr);
    ~SettingBarListItem();

private:
    Ui::SettingBarListItem *ui;
};

#endif // SETTINGBARLISTITEM_H
