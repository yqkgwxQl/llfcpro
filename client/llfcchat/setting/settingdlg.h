#ifndef SETTINGDLG_H
#define SETTINGDLG_H

#include <QDialog>

class IconTextCard;
namespace{
struct SideBarEntry{
    QString _lableName;
    QString _description;
    IconTextCard* _item;
    QWidget* _page;
};
}

namespace Ui {
class SettingDlg;
}

class StateWidget;
class SettingDlg : public QDialog
{
    Q_OBJECT

public:
    explicit SettingDlg(QWidget *parent = nullptr);
    ~SettingDlg();
    void SelectPageBySideBar(StateWidget* target);
private:
    QVector<SideBarEntry> _entries;
    IconTextCard* _curSideBarItem;
    Ui::SettingDlg *ui;
};

#endif // SETTINGDLG_H
