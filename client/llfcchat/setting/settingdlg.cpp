#include "settingdlg.h"
#include "ui_settingdlg.h"
#include "statewidget.h"

SettingDlg::SettingDlg(QWidget *parent)
    : QDialog(parent), ui(new Ui::SettingDlg){
    ui->setupUi(this);
    this->setWindowTitle(tr("设置"));
    this->setWindowIcon(QIcon(":/res/settings.png"));
    this->setWindowFlags(Qt::Dialog);
    this->resize(650, 520);
    QString path(":/res/setting_icon/side_bar_icon/account_and_storage.png");
    QString description(tr("账户与存储"));
    ui->account_and_storage_lb->setIcon(path);
    ui->account_and_storage_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/general.png");
    description = QString(tr("通用"));
    ui->general_lb->setIcon(path);
    ui->general_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/shortcuts.png");
    description = QString(tr("快捷键"));
    ui->shortcuts_lb->setIcon(path);
    ui->shortcuts_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/notification.png");
    description = QString(tr("通知"));
    ui->notifications_lb->setIcon(path);
    ui->notifications_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/plugin.png");
    description = QString(tr("插件"));
    ui->general_lb->setIcon(path);
    ui->general_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/wallpaper.png");
    description = QString(tr("壁纸"));
    ui->wallpaper_lb->setIcon(path);
    ui->wallpaper_lb->setDescription(description);
    path = QString(":/res/setting_icon/side_bar_icon/about_llfcchat.png");
    description = QString(tr("关于llfcchat"));
    ui->about_llfcchat_lb->setIcon(path);
    ui->about_llfcchat_lb->setDescription(description);
    // ui->account_and_storage_lb->setSelected(true);
    ui->stackedWidget->setCurrentWidget(ui->account_and_storage_page);
}

SettingDlg::~SettingDlg(){
    delete ui;
}

void SettingDlg::SelectSideBarAndPage(StateWidget* target){

}
