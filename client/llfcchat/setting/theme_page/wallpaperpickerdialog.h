#ifndef WALLPAPERPICKERDIALOG_H
#define WALLPAPERPICKERDIALOG_H

#include <QWidget>
#include <QDialog>

namespace Ui {
class WallpaperPickerDialog;
}

class WallpaperPickerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WallpaperPickerDialog(QWidget *parent = nullptr);
    ~WallpaperPickerDialog();
public slots:
    void slot_color_changed(QColor color);
    void slot_color_selected(QColor color);
private:
    Ui::WallpaperPickerDialog *ui;
};

#endif // WALLPAPERPICKERDIALOG_H
