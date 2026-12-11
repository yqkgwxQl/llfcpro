#ifndef BACKGROUNDWID_H
#define BACKGROUNDWID_H

#include <QWidget>
#include "global.h"

//这里其实是专门加载壁纸的，原生的除壁纸之外的内容主要是通过qss进行加载的
class BackgroundWid: public QWidget
{
    Q_OBJECT
public:
    struct BackgroundRegion{
        QString _key;
        QRect _rect;
    };
    struct TotalBackgroundRegion{
        QString _key;
        QRect _rect;
        QVector<BackgroundRegion> _subRegion;
    };
public:
    explicit BackgroundWid(QWidget* parent);
    void setRegions(const QVector<TotalBackgroundRegion>& total_regions);
    void updateBackgroundRegions(const QVector<TotalBackgroundRegion>& regions);
    void setRect(QRect rect);
public slots:
    void slot_theme_changed(ThemeChange sig);
protected:
    virtual bool event(QEvent* event)override;
    virtual void showEvent(QShowEvent* event)override;
    virtual void resizeEvent(QResizeEvent* e) override;
    virtual void paintEvent(QPaintEvent* event)override;
private:
    QImage burImage(QImage& src, int blur);

    QRect _rect;    //使用者的rect，方便_source对图片进行裁剪，每个组件使用的源图则是裁剪后的自己所需的源图
    QVector<TotalBackgroundRegion> _regions;
    QImage currentWallpaperCanvas();
    QImage buildCanvas(const QImage& full, int blur);

    qint64 _upstreamCanvasKey = 0;
    QMetaObject::Connection _screenConnection;

    QRect pixelRectInSlice(const QRect& region, qreal dpr)const;
    void paintBase(const TotalBackgroundRegion& region, QPainter& p, const QImage& full);
    void paintSub(const BackgroundRegion& region, QPainter& main_p, const QImage& full);
    QHash<int, QImage> _canvaCaches;     // key = "blur|dpr"：不同缩放屏不能共用切片
    QHash<QString, QImage> _subImgCaches;
};

#endif // BACKGROUNDWID_H
