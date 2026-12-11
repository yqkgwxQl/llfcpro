#include "colorpage.h"
#include "ui_colorpage.h"
#include "../../general/icontextcard.h"
#include "wallpapercolors.h"
#include "../../theme/ThemeManager.h"

ColorPage::ColorPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ColorPage)
{
    ui->setupUi(this);

    _entries = {
                { QString(":/res/setting_icon/theme_icon/color_page/extract_theme.png"), QString(tr("从背景提取主题色")), ui->direct_extract_wid},
                { QString(":/res/setting_icon/theme_icon/color_page/pick_color.png"), QString(tr("从背景取色")), ui->optional_extract_wid},
            };
    for(const auto& entry : _entries){
        entry._item->setInfo(entry._iconPath, entry._description);
        // entry._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
        entry._item->setState("normal", "normal_hover", "normal_press", "", "", "");
    }

    connect(ui->direct_extract_wid, &IconTextCard::clicked, this, [this](){
        auto wallpaper_colors = new WallpaperColors(this);
        auto theme_mgr = ThemeManager::GetInstance();
        WallpaperSnapshot theme_img = theme_mgr->wallpaperImage();
        auto color = wallpaper_colors->extractWallpaperAccent(theme_img.pixels, QSize(656, 615), WallpaperLayoutMode::Fill);
        if(!color)
            return;
        const QColor real_color = color.value_or(QColor());
        ui->color_orb_wid_2->setColor(real_color);
        ui->hex_wid->setText(colorToHex(real_color, false, true));
        // ui->hsl_wid->setText(QString("H %1°   S %2'%'   L %3").
    });
}

ColorPage::~ColorPage()
{
    delete ui;
}
