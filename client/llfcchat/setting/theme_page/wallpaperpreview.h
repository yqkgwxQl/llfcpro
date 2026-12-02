#ifndef WALLPAPERPREVIEW_H
#define WALLPAPERPREVIEW_H

#include <QObject>
#include <QWidget>

class WallpaperPreview : public QWidget
{
    Q_OBJECT
public:
    explicit WallpaperPreview(QWidget *parent = nullptr);
    void setImage(const QPixmap& pm);
protected:
    virtual void paintEvent(QPaintEvent*)override;
private:
    QPixmap _pm;
signals:
};

#endif // WALLPAPERPREVIEW_H
