#include "wallpaperpickerdialog.h"
#include "ui_wallpaperpickerdialog.h"

WallpaperPickerDialog::WallpaperPickerDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::WallpaperPickerDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint, true);
}

WallpaperPickerDialog::~WallpaperPickerDialog(){
    delete ui;
}

void WallpaperPickerDialog::slot_color_changed(QColor color){
        QPalette palette = ui->feedback_swatch_lb->palette();
        palette.setColor(QPalette::Window, color.isValid() ? color : palette.color(QPalette::Base));
        ui->feedback_swatch_lb->setPalette(palette);
        const QString prompt = ui->feedback_msg_lb->text();
        ui->feedback_msg_lb->setText(color.isValid() ? QStringLiteral("%1    RGB %2, %3, %4").arg(color.name().toUpper())
                                    .arg(color.red()).arg(color.green()).arg(color.blue()) : prompt);
}

void WallpaperPickerDialog::slot_color_selected(QColor color){
    accept();
    /*  accept: 1. 把对话框的返回结果标记为「接受/确认」；
                2. 关闭这个对话框;
                3. dialog.exec() 会返回 QDialog::Accepted。*/
}