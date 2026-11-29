#include "wallpaperpage.h"
#include "ui_wallpaperpage.h"

WallpaperPage::WallpaperPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::WallpaperPage)
{
    ui->setupUi(this);
}

WallpaperPage::~WallpaperPage()
{
    delete ui;
}
