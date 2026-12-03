#include "ringslider.h"
#include <QPainter>
#include <QMouseEvent>
#include "theme/ThemeManager.h"

RingSlider::RingSlider(QWidget* parent)
    : QSlider(Qt::Horizontal, parent)
{
    setMinimumHeight(_diameter + 8);
    setTickPosition(QSlider::NoTicks);
}

RingSlider::RingSlider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent)
{
    setMinimumHeight(_diameter + 8);
    setTickPosition(QSlider::NoTicks);
}

qreal RingSlider::percent()const{
    const int range = maximum() - minimum();
    if (range <= 0)
        return 0.0;
    return qreal(value() - minimum()) / range;
}

void RingSlider::setPercent(qreal p){
    p = qBound(0.0, p, 1.0);
    setValue(minimum() + qRound(p * (maximum() - minimum())));
}

int RingSlider::pixelForValue(int v)const{
    const QRect r = trackRect();
    const bool horizontal = (orientation() == Qt::Horizontal);
    const int span = (horizontal ? r.width() : r.height()) - 1;
    if (span <= 0)
        return horizontal ? r.left() : r.top();
    //把 value 从 [min, max] 映射到 [0, span] 的像素偏移
    const int pos = QStyle::sliderPositionFromValue(minimum(), maximum(), v, span, invertedAppearance());

    return (horizontal ? r.left() : r.top()) + pos;
}

int RingSlider::valueForPixel(int px)const{
    const QRect r = trackRect();
    const bool horizontal = (orientation() == Qt::Horizontal);
    const int span = (horizontal ? r.width() : r.height()) - 1;
    if (span <= 0)
        return minimum();
    const int origin = horizontal ? r.left() : r.top();
    const int rel = qBound(0, px - origin, span);

    return QStyle::sliderValueFromPosition(minimum(), maximum(), rel, span, invertedAppearance());
}

QSize RingSlider::sizeHint()const{
    return orientation() == Qt::Horizontal ? QSize(200, _diameter + 8)
                                           : QSize(_diameter + 8, 200);
}

QSize RingSlider::minimumSizeHint()const{
    return orientation() == Qt::Horizontal ? QSize(60, _diameter + 8)
                                           : QSize(_diameter + 8, 60);
}

QPoint RingSlider::handleCenter()const{
    return orientation() == Qt::Horizontal
               ? QPoint(pixelForValue(value()), height() / 2)
               : QPoint(width() / 2, pixelForValue(value()));
}


void RingSlider::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const auto& t = ThemeManager::GetInstance()->tokens();
    //这里拿的是轨道的矩形
    const QRect track = trackRect();
    const int d = _diameter;

    // 1) 轨道
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(t.border));
    p.drawRoundedRect(track, _trackH / 2.0, _trackH / 2.0);

    // 2) 已滑过
    const int span = track.width() - 1;
    const double ratio = (maximum() == minimum()) ? 0.0 : double(value() - minimum()) / (maximum() - minimum());
    const int cx = track.left() + qRound(ratio * span);

    QRect filled(track.left(), track.top(),
                 cx - track.left(), track.height());
    p.setBrush(QColor(t.accentFill));
    p.drawRoundedRect(filled, _trackH / 2.0, _trackH / 2.0);

    // 3) 圆环
    p.setBrush(QColor(t.surface));
    p.setPen(QPen(QColor(t.accentFill), 2));
    p.drawEllipse(QPoint(cx, height() / 2), d / 2, d / 2);
}

//这里拿的是轨道的矩形, 一定要注意!!!!!!!!!!
QRect RingSlider::trackRect() const{
    const int margin = _diameter / 2 + 2;   // 左右各留半个圆环 + 一点余量

    if (orientation() == Qt::Horizontal) {
        return QRect(margin,
                     (height() - _trackH) / 2,
                     width() - 2 * margin,
                     _trackH);
    }

    return QRect((width() - _trackH) / 2,
                 margin,
                 _trackH,
                 height() - 2 * margin);
}

/*
    how to understand  valueFromX?
    eg:
        控件宽度      ：220px
        圆环直径 d    ：16px
        margin = d/2+2 = 10px

        trackRect() 算出来：
          left  = 10
          width = 220 - 2*10 = 200
          right = 10 + 200 - 1 = 209

        滑块范围      ：minimum = 0, maximum = 100

    为什么减 1：像素坐标是离散的，x 能取到 left 和 right 两个端点；
        如果除以 width（200），x=right 时比例是 199/200 = 0.995，永远到不了最大值。除以 span（199）才能让两端分别精确对应 0 和 1。
*/
int RingSlider::valueFromX(int x) const{
    const QRect r = trackRect();
    const int span = r.width() - 1;
    if (span <= 0)
        return minimum();

    const int clamped = qBound(r.left(), x, r.right());
    const double ratio = double(clamped - r.left()) / span;

    return minimum() + qRound(ratio * (maximum() - minimum()));
}

void RingSlider::mousePressEvent(QMouseEvent* e){
    if(e->button() == Qt::LeftButton) {
        _dragging = true;
        setValue(valueFromX(e->position().toPoint().x()));
        e->accept();    //标记事件为已接收，停止向上传递
        return;
    }
    QSlider::mousePressEvent(e);
}

void RingSlider::mouseMoveEvent(QMouseEvent* e){
    if(_dragging){
        setValue(valueFromX(e->position().toPoint().x()));
        e->accept();
        return;
    }
    QSlider::mouseMoveEvent(e);
}

void RingSlider::mouseReleaseEvent(QMouseEvent* e){
    _dragging = false;
    QSlider::mouseReleaseEvent(e);
}