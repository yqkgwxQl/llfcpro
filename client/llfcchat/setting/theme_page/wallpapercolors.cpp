#include "wallpapercolors.h"
#include "global.h"
#include <QMouseEvent>
#include <QPainter>

namespace{
    //把“鼠标在预览图上的位置”换算成“原图里的像素坐标”
    std::optional<QPoint> imagePixelAt(const QImage& image, const QRectF& target, const QPointF& position){
    if(image.isNull() || target.isEmpty())
        return std::nullopt;

    const qreal u = (position.x() - target.x()) / target.width();
    const qreal v = (position.y() - target.y()) / target.height();
    if (u < 0 || u >= 1 || v < 0 || v >= 1)
        return std::nullopt;

    return QPoint(qMin(image.width() - 1, qFloor(u * image.width())),
                  qMin(image.height() - 1, qFloor(v * image.height())));
    }

    struct ColorBucket {
    int count = 0;
    int red = 0;
    int green = 0;
    int blue = 0;

    void add(const QColor& color){
            ++count;
            red += color.red();
            green += color.green();
            blue += color.blue();
        }
    };
};

WallpaperColors::WallpaperColors(QWidget *parent)
    : QWidget(parent){

}

std::optional<QColor> WallpaperColors::extractWallpaperAccent(const QImage& image, const QSize& viewportSize, WallpaperLayoutMode mode){
    if(image.isNull() || viewportSize.isEmpty())
        return std::nullopt;

    // 和主窗口绘制复用同一组布局函数，并将图像的覆盖范围与视口求交。
    const QSize drawnSize = wallpaperFinalSize(mode, image.size(), viewportSize);   //根据对应的model，得出不同的target_size
    const QRectF target(wallpaperPlacement(mode, drawnSize, viewportSize), drawnSize); //根据target_size和model得出对应的target_rect

    const QRectF viewport{QPointF(), QSizeF(viewportSize)};

    const bool tiled = mode == WallpaperLayoutMode::Tile;
    const QRectF visible = tiled ? viewport : target.intersected(viewport); // 和视图正交！！！
    if(target.isEmpty() || visible.isEmpty())
        return std::nullopt;

    //采样64*64
    const QSize grid = visible.size().toSize().scaled(64, 64, Qt::KeepAspectRatio);
    const int columns = qMax(1, grid.width());
    const int rows = qMax(1, grid.height());
    std::array<ColorBucket, 4096> buckets{};
    for(int y = 0; y < rows; ++y){
        for(int x = 0; x < columns; ++x){
            //每行分为64块，每块width: visible.width()/columns   取中心位置，即 (visible.x() + (x + 0.5) * visible.width() / columns , visible.y() + (y + 0.5) * visible.height() / rows)
            QPointF point(visible.x() + (x + 0.5) * visible.width() / columns,
                          visible.y() + (y + 0.5) * visible.height() / rows);
            if(tiled){
                // 当前平铺起点与视口原点相同，取余后回到第一块图的逻辑坐标。
                /*反正平铺   target(0, 0, 300, 200) 每一块都是相同的
                 (750, 450) <===> (150, 50) 且每张图都是一样的，直接取余(fmod)，从第一张图取即可
                ┌─────────┬─────────┬────────┐
                │ tile0   │ tile1   │ tile2  │
                │ 300×200 │ 300×200 │ 部分   │
                ├─────────┼─────────┼────────┤
                │ tile3   │ tile4   │ tile5  │
                │ 300×200 │ 300×200 │ 部分   │
                ├─────────┼─────────┼────────┤
                │ tile6   │ tile7   │ tile8  │
                │ 部分    │ 部分    │ 部分   │
                └─────────┴─────────┴────────┘ */
                point.setX(target.x() + std::fmod(point.x() - target.x(), target.width()));
                point.setY(target.y() + std::fmod(point.y() - target.y(), target.height()));
            }
            //转图片对应的像素位置
            const auto pixel = imagePixelAt(image, target, point);
            if(!pixel)
                continue;
            const QColor color = image.pixelColor(*pixel);
            if(color.alpha() < 128 || color.hsvSaturationF() < 0.08
                || color.valueF() < 0.12 || color.valueF() > 0.97)
                continue;
            //r,g,b低4位舍去，高4位留下     r r r r | g g g g | b b b b
            const unsigned key = (unsigned(color.red() >> 4) << 8)
                                 | (unsigned(color.green() >> 4) << 4)
                                 | unsigned(color.blue() >> 4);
            buckets[key].add(color);
        }
    }

    // 根据桶内平均色的饱和度调整票数。固定索引顺序使同分结果可重复。
    qreal bestScore = 0;
    const ColorBucket* best = nullptr;
    for(const auto& bucket : buckets){
        if (bucket.count == 0)
            continue;
        //计算饱和度
        const int max = qMax(bucket.red, qMax(bucket.green, bucket.blue));
        const int min = qMin(bucket.red, qMin(bucket.green, bucket.blue));
        const qreal saturation = qreal(max - min) / max;

        /*1.score 为什么乘 count?防止壁纸里一个非常鲜艳的小点可能战胜一大片主色
        2.0.5 + saturation ————> 0.5 ~ 1.5
            完全灰的颜色：权重 0.5
            最鲜艳的颜色：权重 1.5

            也就是：
                鲜艳颜色的单位像素价值
                最多是灰色颜色的 3 倍*/
        const qreal score = bucket.count * (0.5 + saturation);
        if (score > bestScore){
            bestScore = score;
            best = &bucket;
        }
    }
    if(!best)
        return std::nullopt;

    return QColor(qRound(qreal(best->red) / best->count),
                  qRound(qreal(best->green) / best->count),
                  qRound(qreal(best->blue) / best->count));
}

WallpaperSampleView::WallpaperSampleView(const QImage& image, QWidget* parent)
    :QWidget(parent), _image(image){
    setMouseTracking(true);
        //- 默认：`false`，**只有按下鼠标键移动时，才会触发 `mouseMoveEvent`**；鼠标悬浮、不按按键移动不会收到移动事件。
        // - 设置为 `true`：**不需要按下鼠标，鼠标在控件上移动就持续触发 `mouseMoveEvent`**。
    setCursor(Qt::CrossCursor);
    setMinimumSize(180, 120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void WallpaperSampleView::mouseMoveEvent(QMouseEvent* event){
    _cursor = event->position();
    _hoverPixel = imagePixelAt(_image, imageRect(), _cursor);
    const QColor color = _hoverPixel ? _image.pixelColor(*_hoverPixel) : QColor();
    emit sig_color_changed(color.alpha() > 0 ? color : QColor());
    update();
}

void WallpaperSampleView::leaveEvent(QEvent* event){
    _hoverPixel.reset();
    emit sig_color_changed(QColor());
    update();
    QWidget::leaveEvent(event);
}

void WallpaperSampleView::mousePressEvent(QMouseEvent* event){
    if (event->button() != Qt::LeftButton)
        return;

    const auto pixel = imagePixelAt(_image, imageRect(), event->position());
    if(!pixel)
        return;

    const QColor color = _image.pixelColor(*pixel);
    if(color.alpha() > 0)
        emit sig_color_selected(color);
}

void WallpaperSampleView::paintEvent(QPaintEvent*){
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Base));
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    /*painter.drawImage(
        targetRect,   // 画到界面上的哪个矩形
        image,        // 从哪张图取
        sourceRect    // 只取图中的哪一块
    ); */
    painter.drawImage(imageRect(), _image, QRectF(_image.rect()));
    if(_hoverPixel)
        paintMagnifier(painter, *_hoverPixel);
}


QRectF WallpaperSampleView::imageRect() const{
    const QSize available = size() - QSize(16, 16);
    const QSize drawn = _image.size().scaled(available, Qt::KeepAspectRatio);
    return QRectF((width() - drawn.width()) * 0.5, (height() - drawn.height()) * 0.5,
                  drawn.width(), drawn.height());
}

void WallpaperSampleView::paintMagnifier(QPainter& painter, const QPoint& pixel) const{
    constexpr int extent = 96;  // 放大镜宽高
    constexpr int offset = 18;  // 放大镜和鼠标之间的间距
    constexpr int footprint = 13;  // 从原图中取 13×13 个像素
    const qreal left = _cursor.x() + offset + extent <= width()
                           ? _cursor.x() + offset : _cursor.x() - offset - extent;
    const qreal top = _cursor.y() + offset + extent <= height()
                          ? _cursor.y() + offset : _cursor.y() - offset - extent;

    const QRectF lens(qBound(0.0, left, qreal(width() - extent)),
                      qBound(0.0, top, qreal(height() - extent)), extent, extent);
    //原图 13×13 像素 → 放大到界面上的 96×96
    const QRect source(pixel.x() - footprint / 2, pixel.y() - footprint / 2,
                       footprint, footprint);  //以 pixel 为中心的 13×13 区域
    const QRect available = source.intersected(_image.rect());
    const qreal scale = qreal(extent) / footprint;

    // 图像边缘只画仍然有效的部分，镜头中心继续对准同一个被采样像素。
    const QRectF zoomed(lens.x() + (available.x() - source.x()) * scale,
                        lens.y() + (available.y() - source.y()) * scale,
                        available.width() * scale, available.height() * scale);
    painter.fillRect(lens, palette().color(QPalette::Base));
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);  //关闭平滑后：每个源像素被放大成一个小方块
    painter.drawImage(zoomed, _image, QRectF(available));
    painter.setPen(Qt::white);
    painter.drawRect(lens.adjusted(0, 0, -1, -1));
    painter.drawRect(QRectF(lens.center() - QPointF(scale / 2, scale / 2), QSizeF(scale, scale)));
}