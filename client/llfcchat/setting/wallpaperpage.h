#ifndef WALLPAPERPAGE_H
#define WALLPAPERPAGE_H

#include <QDialog>

namespace Ui {
class WallpaperPage;
}

class WallpaperPage : public QDialog
{
    Q_OBJECT

public:
    explicit WallpaperPage(QWidget *parent = nullptr);
    ~WallpaperPage();

private:
    Ui::WallpaperPage *ui;
};

#endif // WALLPAPERPAGE_H
