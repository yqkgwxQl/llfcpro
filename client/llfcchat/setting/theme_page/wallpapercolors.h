#ifndef WALLPAPERCOLORS_H
#define WALLPAPERCOLORS_H

#include <QWidget>

enum class WallpaperLayoutMode;
class WallpaperColors : public QWidget
{
    Q_OBJECT
public:
    explicit WallpaperColors(QWidget *parent = nullptr);
    std::optional<QColor> extractWallpaperAccent(const QImage& image, const QSize& viewportSize, WallpaperLayoutMode mode);
signals:
};

class WallpaperSampleView final : public QWidget{
    Q_OBJECT
public:
    WallpaperSampleView(const QImage& image, QWidget* parent = nullptr);
protected:
    virtual void mouseMoveEvent(QMouseEvent *event);
    virtual void leaveEvent(QEvent *event);
    virtual void mousePressEvent(QMouseEvent *event);
    virtual void paintEvent(QPaintEvent *event);
signals:
    void sig_color_changed(QColor color);
    void sig_color_selected(QColor color);
private:
    QRectF imageRect()const;
    void paintMagnifier(QPainter& painter, const QPoint& pixel) const;

    QImage _image;
    QPointF _cursor;
    std::optional<QPoint> _hoverPixel;
};

#endif // WALLPAPERCOLORS_H
