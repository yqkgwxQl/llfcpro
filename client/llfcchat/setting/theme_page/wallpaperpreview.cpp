#include "wallpaperpreview.h"
#include <QPainter>
#include <QStyleOption>
#include "../../theme/backgroundwid.h"
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsBlurEffect>

WallpaperPreview::WallpaperPreview(QWidget *parent)
    : QWidget(parent), _pm(QPixmap()), _blur(0), _opacity(1.0){

}

void WallpaperPreview::setImage(const QPixmap &pm){
    _pm = pm;
    update();
}

void WallpaperPreview::setPreviewOpacity(qreal opacity){
    _opacity = opacity;
    update();
}

void WallpaperPreview::setPreviewBlur(int blur){
    _blur = blur;
    update();
}

QPixmap WallpaperPreview::burImage(QPixmap& src, int blur){
    const QRectF srcRect(0, 0, src.width(), src.height());
    QGraphicsScene scene;
    scene.setSceneRect(srcRect);
    auto* item = new QGraphicsPixmapItem(src);
    auto* fx   = new QGraphicsBlurEffect;
    fx->setBlurRadius(blur);
    item->setGraphicsEffect(fx);
    scene.addItem(item);

    QPixmap out(src.size());
    //out为透明图，作为painter的图底（自己作为图底透明，不要影响在它上面绘制的模糊图）
    out.fill(Qt::transparent);
    QPainter painter(&out);
    scene.render(&painter, QRectF(out.rect()), srcRect);
    painter.end();

    return out;
}

void WallpaperPreview::paintEvent(QPaintEvent *){

    QPainter p(this);
    QStyleOption opt;
    opt.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);

    if(_pm.isNull()) return;

    //进行模糊处理
    QPixmap blur_out = _pm;
    if(_blur > 0){
        if(!_blur_to_pm.contains(_blur)){
            blur_out = burImage(_pm, _blur);
            _blur_to_pm[_blur] = blur_out;
        }else{
            blur_out = _blur_to_pm[_blur];
        }
    }

    p.setOpacity(_opacity);
    // 留出边框和圆角的安全内边距，避免图片盖住 1px 边框
    QRect box = rect().adjusted(5, 5, -5, -5);
    QSize target = blur_out.size().scaled(box.size(), Qt::KeepAspectRatio);
    QRect r(QPoint(0, 0), target);
    r.moveCenter(box.center());
    p.drawPixmap(r, blur_out);                          // 完整显示、居中
}

void WallpaperPreview::resizeEvent(QResizeEvent *event){
    _blur_to_pm.clear();
    QWidget::resizeEvent(event);
}
