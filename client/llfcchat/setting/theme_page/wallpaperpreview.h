#ifndef WALLPAPERPREVIEW_H
#define WALLPAPERPREVIEW_H

#include <QWidget>
#include <QPixmap>

class WallpaperPreview : public QWidget
{
    Q_OBJECT
public:
    explicit WallpaperPreview(QWidget* parent = nullptr);
    ~WallpaperPreview() override = default;

    void setImage(const QPixmap& pm);
    void setPreviewOpacity(qreal opacity);
    void setPreviewBlur(int blur);
    QPixmap burImage(QPixmap& src, int blur);
protected:
    void paintEvent(QPaintEvent*) override;
    virtual void resizeEvent(QResizeEvent *event)override;
private:
    QPixmap _pm;
    int _blur;
    qreal _opacity;
    QHash<int, QPixmap> _blur_to_pm;
};

#endif // WALLPAPERPREVIEW_H
