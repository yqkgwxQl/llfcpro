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
public:
    explicit BackgroundWid(QWidget* parent);

    void setRegions(const QVector<BackgroundRegion>& regions);
    void removeBackgroundRegions(const QVector<BackgroundRegion>& regions);
    void addBackgroundRegions(const QVector<BackgroundRegion>& regions);
    void updateBackgroundRegions(const QVector<BackgroundRegion>& regions);
    void setRect(QRect rect);
    QImage buildCanvas(int blur);
public slots:
    void slot_themeChanged(ThemeChange sig);
protected:
    virtual void resizeEvent(QResizeEvent* e) override;
    virtual void paintEvent(QPaintEvent* event)override;
private:
    QImage burImage(QImage& src, int blur);

    QRect _rect;    //使用者的rect，方便_source对图片进行裁剪，每个组件使用的源图则是裁剪后的自己所需的源图
    QVector<BackgroundRegion> _regions;
    QHash<QString, QImage> _canvaCaches;     // key = "blur|dpr"：不同缩放屏不能共用切片
};

#endif // BACKGROUNDWID_H
