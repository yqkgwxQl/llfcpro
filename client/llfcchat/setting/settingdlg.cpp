#include "settingdlg.h"
#include "ui_settingdlg.h"
#include <QVector>
#include "general/icontextcard.h"

SettingDlg::SettingDlg(QWidget *parent)
    : QDialog(parent), _curSideBarItem(nullptr), ui(new Ui::SettingDlg){
    ui->setupUi(this);
    this->setWindowTitle(tr("设置"));
    this->setWindowIcon(QIcon(":/res/settings.png"));
    setWindowFlags(Qt::Dialog);
        // 允许窗口小于布局的理想尺寸
    layout()->setSizeConstraint(QLayout::SetNoConstraint);
    setMinimumSize(480, 360);
    this->resize(750, 590);

    _entries = {
        { QString("account_and_storage"), QString(tr("账号与存储")), ui->account_and_storage_lb, ui->account_and_storage_page },
        { QString("general"), QString(tr("通用")), ui->general_lb,             ui->general_page },
        { QString("shortcuts"), QString(tr("快捷键")), ui->shortcuts_lb,           ui->shortcuts_page },
        { QString("notifications"), QString(tr("通知")), ui->notifications_lb,       ui->notifications_page },
        { QString("plugin"), QString(tr("插件")), ui->plugin_lb,              ui->plugin_page },
        { QString("theme"), QString(tr("主题")), ui->theme_lb,           ui->theme_page },
        { QString("about_llfcchat"), QString(tr("关于llfcchat")), ui->about_llfcchat_lb,      ui->about_llfcchat_page },
   };

    for(const auto& entry : _entries){
        entry._item->setInfo(QString(":/res/setting_icon/side_bar_icon/%1.png").arg(entry._lableName), entry._description);

        entry._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
        connect(entry._item, &IconTextCard::clicked, this, [this, entry](){
            for(const auto& e : _entries){
                if(e._item != entry._item)
                    e._item->setSelected(false);
            }
            if(_curSideBarItem != entry._item){
                _curSideBarItem = entry._item;
                entry._item->setSelected(true);
                ui->stackedWidget->setCurrentWidget(entry._page);
            }
        });
    }
    //QVBoxLayout 在“有剩余空间、又没有可拉伸项”时，会把剩余空间平均加到每个 item 之间——即使你把 item 的高度锁死为 37。 ————> 所以settingdlg.ui里的setting_side_bar除了七个组件，底部需要加上个弹簧orage_page);
    ui->account_and_storage_lb->setSelected(true);
    _curSideBarItem = ui->account_and_storage_lb;
    ui->stackedWidget->setCurrentWidget(ui->account_and_storage_page);
}

SettingDlg::~SettingDlg(){
    delete ui;
}

// void SettingDlg::SelectPageBySideBar(QLable* target){

// }
