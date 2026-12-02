#include "wallpaperpreview.h"
#include <QPainter>

WallpaperPreview::WallpaperPreview(QWidget *parent)
    : QWidget{parent}
{}

void WallpaperPreview::setImage(const QPixmap &pm){
    _pm = pm;
    update();
}

void WallpaperPreview::paintEvent(QPaintEvent *){
    QPainter p(this);
    p.fillRect(rect(), palette().window());        // 底色
    if (_pm.isNull()) return;

    // QRect box = rect().adjusted(8, 8, -8, -8);     // 内边距
    QRect box = rect();
    QSize target = _pm.size().scaled(box.size(), Qt::KeepAspectRatio);
    QRect r(QPoint(0, 0), target);
    r.moveCenter(box.center());
    p.drawPixmap(r, _pm);                          // 完整显示、居中
}
