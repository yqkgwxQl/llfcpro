#include "backgroundpage.h"
#include "ui_backgroundpage.h"
#include "general/icontextcard.h"
#include "general/icontext2card.h"
#include "general/clickablelabel.h"
#include "theme/ThemeManager.h"
#include <QScrollBar>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDir>
#include <QImageReader>
#include <QMessageBox>

BackgroundPage::BackgroundPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::BackgroundPage){
    ui->setupUi(this);

    QPixmap pm(ThemeManager::GetInstance()->wallpaperPath());
    ui->preview_wallpaper_wid->setImage(pm);

    auto theme_mgr = ThemeManager::GetInstance();
    ui->alpha_wid->setText(tr("背景不透明度"));
    ui->alpha_wid->bindSliderValue(0, 100, theme_mgr->wallpaperOpacity() * 100, QString("%"));
    ui->blur_wid->setText(tr("背景模糊"));
    ui->blur_wid->bindSliderValue(0, 40, theme_mgr->wallpaperBlur(), QString("px"));
    connect(ui->alpha_wid, &SliderWid::sig_value_changed, this, [this, theme_mgr](int v){
        theme_mgr->setWallpaperOpacity(v / 100.0);
        ui->preview_wallpaper_wid->setPreviewOpacity(v / 100.0);
    });
    connect(ui->blur_wid, &SliderWid::sig_value_changed, this, [this, theme_mgr](int v){
        theme_mgr->setWallpaperBlur(v);
        ui->preview_wallpaper_wid->setPreviewBlur(v);
    });
    _entries = {
                { QString(":/res/global/upload.png"), QString(tr("选择图片")), ui->select_img_wid_4},
                { QString(":/res/global/remove.png"), QString(tr("移除背景")), ui->remove_img_wid_4},
            };
    for(const auto& entry : _entries){
        entry._item->setInfo(entry._iconPath, entry._description);
        // entry._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
        entry._item->setState("normal", "normal_hover", "normal_press", "", "", "");
    }

    _labelItems = {
        {QString("填充"), ui->fill_lb, WallpaperLayoutMode::Fill},
        {QString("适应"), ui->fit_lb, WallpaperLayoutMode::Fit},
        {QString("居中"), ui->center_lb, WallpaperLayoutMode::Center},
        {QString("平铺"), ui->tile_lb, WallpaperLayoutMode::Tile},
    };
    for(const auto& label : _labelItems){
        label._item->setText(label._labelName);
        label._item->setState("normal", "normal_hover", "normal_press", "select", "select_hover", "select_press");
        connect(label._item, &ClickableLabel::clicked, this, [theme_mgr, label, this](){
            for(auto& label_2 : _labelItems){
                if(label_2._item == label._item)
                    continue;
                label_2._item->setSelected(false);
            }
            if(label._mode == theme_mgr->wallpaperMode())
                return;
            theme_mgr->setWallpaperMode(label._mode);
        });
    }
    for(auto& label : _labelItems){
        if(label._mode == theme_mgr->wallpaperMode())
            label._item->setSelected(true);
    }

    // 选择图片：打开系统文件对话框，选完立即应用到壁纸并预览
    connect(ui->select_img_wid_4, &IconTextCard::clicked, this, [this](){
        const QString system_pic_path = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        const QString path = QFileDialog::getOpenFileName(this,
                                                          tr("选择壁纸"),
                                                          system_pic_path.isEmpty() ? QDir::homePath() : system_pic_path,
                                                          tr("图片文件 (*.png *.jpg *.jpeg *.bmp *.webp);;所有文件 (*.*)"));
        // 用户点了取消
        if(path.isEmpty())
            return;
        QImageReader reader(path);
        if(!reader.canRead()){
            QMessageBox::warning(this, tr("无法打开图片"), tr("不支持或已损坏的图片文件：\n%1").arg(path));
            return;
        }
        auto* tm = ThemeManager::GetInstance().get();
        tm->setWallpaperPath(path);   // 会 emit sigChanged
        tm->save();                   // 写入 theme.ini

        ui->preview_wallpaper_wid->setImage(QPixmap(path));
    });

    // 移除背景
    connect(ui->remove_img_wid_4, &ClickableWidget::clicked, this, [this]{
        auto* tm = ThemeManager::GetInstance().get();
        tm->setWallpaperPath(QString());
        tm->save();

        ui->preview_wallpaper_wid->setImage(QPixmap());
    });
}

BackgroundPage::~BackgroundPage()
{
    delete ui;
}
