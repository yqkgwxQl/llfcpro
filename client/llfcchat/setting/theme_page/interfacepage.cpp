#include "interfacepage.h"
#include "ui_interfacepage.h"
#include "ctralphaandblurwid.h"
#include <QStandardPaths>
#include <QDir>
#include <QSettings>

InterfacePage::InterfacePage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::InterfacePage)
{
    ui->setupUi(this);
    _BoxItems = {
        // {":/res/setting_icon/theme_icon/interface_page/main_background.png", tr("主背景"), ui->main_background_wid},
        // {":/res/setting_icon/theme_icon/interface_page/sidebar.png", tr("侧边栏"), ui->side_bar_wid},
        // {":/res/setting_icon/theme_icon/interface_page/input_control.png", tr("输入框"), ui->input_box_wid},
        // {":/res/setting_icon/theme_icon/interface_page/chat_textbox.png", tr("对话文本框"), ui->chat_text_box_wid},
        // {":/res/setting_icon/theme_icon/interface_page/settings_ui.png", tr("设置页面"), ui->setting_page_wid},
        // {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("悬浮项控制面板"), ui->hover_ctr_panel_wid},
        {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("侧边栏2"), QStringLiteral("sideBar"), ui->side_bar_2_wid},
        {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("聊天列表/联系人列表/搜索列表"), QStringLiteral("list"), ui->list_wid},
        {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("聊天总界面"), QStringLiteral("chat"), ui->chat_page_wid},
    };
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QSettings s(dir + QStringLiteral("/theme.ini"), QSettings::IniFormat);
    s.beginGroup(QString::fromUtf8("theme"));   //这里以后要改进

    for(const auto& box_item : _BoxItems){
        box_item.item_->setInfo(box_item.iconPath_, box_item.description_);
        int alpha_value = qRound((s.value("wpOpacity_" + box_item.surfaceKey_, 1.0).toDouble()) * 100);
        int blur_value = s.value("blur_" + box_item.surfaceKey_, 0).toInt();
        box_item.item_->setSliderValue(box_item.surfaceKey_, alpha_value, blur_value);
    }
    s.endGroup();
}

InterfacePage::~InterfacePage()
{
    delete ui;
}
