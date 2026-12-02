#include "themepage.h"
#include "ui_themepage.h"
#include "general/icontextcard.h"

ThemePage::ThemePage(QWidget *parent)
    : QWidget(parent), ui(new Ui::ThemePage){
    ui->setupUi(this);
    ui->theme_wid->setInfo(":/res/setting_icon/side_bar_icon/theme.png", "主题", "外观定制");
    _entries = {
        { QString("color"), QString(tr("色彩")), ui->color_wid, ui->color_page },
        { QString("interface"), QString(tr("界面")), ui->interface_wid,             ui->interface_page },
        { QString("font"), QString(tr("字体")), ui->font_wid,           ui->font_page },
        { QString("background"), QString(tr("背景")), ui->background_wid,       ui->background_page },
        { QString("config"), QString(tr("配置")), ui->config_wid,              ui->config_page },
    };

    for(const auto& entry : _entries){
        entry._item->setInfo(QString(":/res/setting_icon/theme_icon/%1.png").arg(entry._lableName), entry._description);
        entry._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
        connect(entry._item, &IconTextCard::clicked, this, [this, entry](){
            for(const auto& e : _entries){
                if(e._item != entry._item)
                    e._item->setSelected(false);
            }
            if(_curTopBarItem != entry._item){
                _curTopBarItem = entry._item;
                entry._item->setSelected(true);
                ui->stackedWidget->setCurrentWidget(entry._page);
            }
        });
    }
    //QVBoxLayout 在“有剩余空间、又没有可拉伸项”时，会把剩余空间平均加到每个 item 之间——即使你把 item 的高度锁死为 37。 ————> 所以settingdlg.ui里的setting_side_bar除了七个组件，底部需要加上个弹簧orage_page);
    ui->background_wid->setSelected(true);
    _curTopBarItem = ui->background_wid;
    ui->stackedWidget->setCurrentWidget(ui->background_page);
}

ThemePage::~ThemePage()
{
    delete ui;
}
