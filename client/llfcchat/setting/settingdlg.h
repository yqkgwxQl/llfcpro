#ifndef SETTINGDLG_H
#define SETTINGDLG_H

#include <QDialog>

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
public:
    void slot_switch_account_and_storage_page();
    void slot_switch_wallpaper_page();
private:
    Ui::SettingDlg *ui;
};

#endif // SETTINGDLG_H
