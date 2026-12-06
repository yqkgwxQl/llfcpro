#include "interfacepage.h"
#include "ui_interfacepage.h"
#include "ctralphaandblurwid.h"
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include "theme/ThemeManager.h"

InterfacePage::InterfacePage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::InterfacePage)
{
    ui->setupUi(this);
    _BoxItems = {
        {":/res/setting_icon/theme_icon/interface_page/sidebar.png", tr("侧边栏"),  QStringLiteral("sideBar"), ui->side_bar_wid},
        {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("聊天列表/联系人列表/搜索列表"), QStringLiteral("list"), ui->theme_list_wid},

        {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("右侧标题栏"), QStringLiteral("title"), ui->title_wid},
        {":/res/setting_icon/theme_icon/interface_page/chat_textbox.png", tr("对话文本框"),  QStringLiteral("chat"), ui->chat_text_box_wid},
        {":/res/setting_icon/theme_icon/interface_page/chat_textbox.png", tr("工具栏"),  QStringLiteral("toolbar"), ui->tool_wid},
        {":/res/setting_icon/theme_icon/interface_page/input_control.png", tr("输入框"),  QStringLiteral("edit"), ui->input_box_wid},
        {":/res/setting_icon/theme_icon/interface_page/chat_textbox.png", tr("发送栏"),  QStringLiteral("send"), ui->send_wid},

        // {":/res/setting_icon/theme_icon/interface_page/settings_ui.png", tr("设置页面"),  QStringLiteral("sideBar"), ui->setting_page_wid},
        // {":/res/setting_icon/theme_icon/interface_page/dialog_panel.png", tr("悬浮项控制面板"),  QStringLiteral("sideBar"), ui->hover_ctr_panel_wid},
    };

    _BoxMainItems = {
        {":/res/setting_icon/theme_icon/interface_page/main_background.png", tr("主背景"),
            {
                {QStringLiteral("title"), ui->title_wid},
                {QStringLiteral("chat"), ui->chat_text_box_wid},
                {QStringLiteral("toolbar"), ui->tool_wid},
                {QStringLiteral("edit"), ui->input_box_wid},
                {QStringLiteral("send"), ui->send_wid}
            }
        },
        {


        }
    };
    auto theme_mgr = ThemeManager::GetInstance();
    for(const auto& box_item : _BoxItems){
        box_item.item_->setInfo(box_item.iconPath_, box_item.description_);
        int alpha_value = theme_mgr->surfaceWpOpacity(box_item.surfaceKey_) * 100;
        int blur_value = theme_mgr->surfaceBlur(box_item.surfaceKey_);
        box_item.item_->setSliderValue(box_item.surfaceKey_, alpha_value, blur_value);
    }

    for(const auto& box_main_item : _BoxMainItems){
        box_main_item.mainItem_->setInfo(box_main_item.iconPath_, box_main_item.description_);

    }
}

InterfacePage::~InterfacePage(){
    delete ui;
}
