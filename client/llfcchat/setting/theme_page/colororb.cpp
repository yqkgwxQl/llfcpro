#include "colororb.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QGraphicsScene>
#include <QGraphicsBlurEffect>
#include <qgraphicsitem.h>

namespace{
    constexpr qreal RingSize = 118.0;   //外环基准尺寸
    constexpr qreal BodyInset = 13.0;   //球体相对外环内缩
    constexpr qreal CornerRatio = 0.28; //圆角半径 = 球宽 x 0.28
    constexpr qreal SidePadding = 12.0; //左右留白
    constexpr qreal VerticalPadding = 16.0; //上下留白
};
ColorOrb::ColorOrb(QWidget *parent)
    : QWidget{parent}{

    _ringAnim = new QPropertyAnimation(this, "ringAngle", this);
    _ringAnim->setStartValue(0.0);
    _ringAnim->setEndValue(360.0);
    _ringAnim->setDuration(7000);          // 7 秒一圈
    _ringAnim->setLoopCount(-1);           // 无限循环
    _ringAnim->setEasingCurve(QEasingCurve::Linear);    //动画是匀速的
}

qreal ColorOrb::ringOpacity(const QColor& accent, const QColor& background){
    const int contrast = qMax(qAbs(accent.red() - background.red()),
                              qMax(qAbs(accent.green() - background.green()),
                                   qAbs(accent.blue() - background.blue())));
    return qBound(0.08, 18.0 / qMax(1, contrast), 0.90);
}

void ColorOrb::paintSoftRing(QPainter& painter, const QRectF& outer, QColor color, qreal opacity, qreal angle,  qreal dpr){
    const qreal diameter = outer.width();   //直径
    const qreal radius = diameter * 0.5;    //半径
    const QRectF bounds(0, 0, diameter, diameter);  //直径所对应的矩形
    const QPointF center = bounds.center();
    const int pixels = qCeil(diameter * dpr);       //物理像素数
    QImage layer(pixels, pixels, QImage::Format_ARGB32_Premultiplied);
    layer.setDevicePixelRatio(dpr);
    layer.fill(Qt::transparent);

    //角向渐变圆盘
    color.setAlpha(255);
    QColor clear = color;   //clear(rgb, 0) | Qt::transparent((0, 0, 0), 0)
    clear.setAlpha(0);
    QConicalGradient angular(center, angle);    //angle：起始角度
    angular.setStops({{0.00, clear}, {0.30, clear}, {0.46, color},
                      {0.62, clear}, {0.76, clear}, {0.90, color},
                      {1.00, clear}});

    /*
        DestinationIn：
            结果 alpha = 目标 alpha × 源 alpha
            结果颜色 = 目标颜色 × 源 alpha

        目标 Destination = 画布上已经有的像素 !!!!!
        源   Source      = 这次新画上去的像素

        目标 = layer 上已经存在的角向渐变圆盘
        源   = 这次 fillRect 用的 mask 径向渐变

        最终结果：
            位置                目标 alpha   源 alpha   结果
            圆心                  1            0          0
            圆弧经过的环带          1            1          1    ————> 其实angular_alpha(0-255, 255-0)是变化的  radial_alpha是(255)
            圆弧之间的环带          0            1          0
            环内侧羽化处            1            0.5        0.5  ————> 其实angular_alpha(0-255, 255-0)和radial_alpha都是变化的(0-255)
            圆外                   0            1          0

        ---------------这里可以查看图片"llfcchatpro\docs\some_img_resolve\color_orb.png"，进行理解
    */
    QRadialGradient mask(center, radius); //————> 可以说只有 外环 - 3.5 px ----- 外环 这3.5px是有部分扇形区域是有东西的
    // mask.setStops({{0.0, Qt::transparent}, {(radius - 3.5) / radius, Qt::transparent},
    //                {(radius - 2.5) / radius, Qt::black}, {1.0, Qt::black}});
    mask.setStops({{0.0, Qt::transparent}, {(radius - 5.5) / radius, Qt::transparent},
                   {(radius - 2.5) / radius, Qt::black}, {1.0, Qt::black}});
    {
        QPainter layerPainter(&layer);
        layerPainter.setRenderHint(QPainter::Antialiasing);
        layerPainter.setPen(Qt::NoPen);
        layerPainter.setBrush(angular);
        layerPainter.drawEllipse(bounds);
        layerPainter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        layerPainter.fillRect(bounds, mask);
    }

    painter.save();
    painter.setOpacity(opacity);
    painter.drawImage(outer.topLeft(), layer);
    painter.restore();

}

//生成一张“球体柔和外投影”的离屏图片
/*   创建物理像素 mask
    → 在 mask 上画一个缩小、下移的圆角矩形
    → 用 QGraphicsBlurEffect 模糊
    → 渲染到 result
    → 设置 DPR 返回
 */
QImage ColorOrb::renderBodyShadow(const QSize& size, const QRectF& body, QColor color, qreal dpr){
        //size是组件的size， body是内圆
    const QSize pixelSize(qCeil(size.width() * dpr), qCeil(size.height() * dpr));
    QImage mask(pixelSize, QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);

    const qreal unit = body.width() / (RingSize - 1.0 - 2.0 * BodyInset);  // ————> 1
    const qreal shrink = 8.0 * unit;
    const QRectF shadowRect = body.adjusted(shrink, shrink, -shrink, -shrink)
                                  .translated(0, 15.0 * unit);  //.translated(0, 15.0 * unit); 下移
    const qreal radius = shadowRect.width() * CornerRatio;
    /*
     body = QRectF(25, 29, 91, 91) ————> x1,y1,x2,y2(25, 25, 116, 120)
     shadowRect: (33, 52, 75, 75)
    */

    QPainterPath outline;
    outline.addRoundedRect(shadowRect, radius, radius, Qt::AbsoluteSize);
    color.setAlpha(128);
    {
        QPainter maskPainter(&mask);
        maskPainter.scale(dpr, dpr);
        maskPainter.setRenderHint(QPainter::Antialiasing);
        maskPainter.fillPath(outline, color);
    }

    const QRectF pixelRect(mask.rect());
    QGraphicsScene scene(pixelRect);
    auto* item = scene.addPixmap(QPixmap::fromImage(mask));
    auto* blur = new QGraphicsBlurEffect;
    blur->setBlurRadius(17.0 * unit * dpr);
    blur->setBlurHints(QGraphicsBlurEffect::QualityHint);
    item->setGraphicsEffect(blur);

    QImage result(pixelSize, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    {
        QPainter shadowPainter(&result);
        scene.render(&shadowPainter, pixelRect, pixelRect);
    }
    result.setDevicePixelRatio(dpr);
    return result;
}

void ColorOrb::paintSphere(QPainter& painter, const QPainterPath& bodyPath, const QRectF& orbRect){
    //1、球体底色++++++++++++
    painter.fillPath(bodyPath, QBrush(_color));

    //2、球内底部暗部：只压底部约 30%++++++++++++ ————> 只有球体内部、70% 以下的部分会被逐渐压暗。
    /* QLinearGradient(x1, y1, x2, y2)
        这里四个参数是两个点：
           P1 = (0, orbRect.top() + orbRect.height() * 0.70)
           P2 = (0, orbRect.bottom())

           P1 在球体 70% 高度处，颜色透明；
           P2 在球体底部，颜色为黑色 alpha=40；
           中间从透明渐变到黑色。

           x1 和 x2 都是 0，所以是纯垂直渐变；
           只压暗球体底部，不形成一个大黑圆。 */
    QLinearGradient innerShade(
        0, orbRect.top() + orbRect.height() * 0.70,
        0, orbRect.bottom());

    innerShade.setColorAt(0.0, Qt::transparent);
    innerShade.setColorAt(1.0, QColor(0, 0, 0, 40));

    painter.fillPath(bodyPath, QBrush(innerShade));

    //3、左上高光：半径 0.44W，透明停止点 1.0++++++++++
    QRadialGradient highlight(
        orbRect.topLeft() + QPointF(orbRect.width() * 0.32,
                                    orbRect.height() * 0.28),
        orbRect.width() * 0.44);
    /*RadialGradient(center, radius);
                center：高光最亮的中心点；
                radius：高光从中心向外扩散到多远。
            它按距离圆心的远近决定颜色：
                距离 0        → 最亮
                距离 0.44 R   → 完全透明
                距离 > 0.44R  → 保持最后的透明色*/
    highlight.setColorAt(0.0, QColor(255, 255, 255, 165));
    highlight.setColorAt(0.55, QColor(255, 255, 255, 48));
    highlight.setColorAt(1.0, Qt::transparent);

    painter.fillPath(bodyPath, QBrush(highlight));
}

void ColorOrb::showEvent(QShowEvent* e){
    if(_ringAnim && _ringAnim->state() != QAbstractAnimation::Running)
        _ringAnim->start();
    QWidget::showEvent(e);
}

void ColorOrb::hideEvent(QHideEvent* e){
    if(_ringAnim)
        _ringAnim->stop();
    QWidget::hideEvent(e);
}

QSize ColorOrb::sizeHint()const{
    return QSize(qCeil(RingSize + 2 * SidePadding),
                 qCeil(RingSize + 2 * VerticalPadding));
}
    /*
控件 142×150
┌──────────────────────────────┐
│ 12.5px                       │
│    ┌────────────────────┐    │
│    │  outer 117×117      │    │
│    │    ┌──────────┐    │    │
│    │    │ 球体 91×91│    │    │
│    │    └──────────┘    │    │
│    └────────────────────┘    │
│ 16.5px                       │
└──────────────────────────────┘

    Ringsize = 118.0; // 外环基准尺寸
    BodyInset = 13.0;//球体相对外环内缩 ————> 内环： 118-13*2-1 = 91 91*91

    sidePadding = 12.0;//左右留白
    VerticalPadding = 16.0; //上下留白
    1：留出约 1px 防止抗锯齿边缘被控件边界裁掉
所以 12.5px 16.5px 117*117 91*91
    */


void ColorOrb::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal side = qMin(RingSize, qMin(width() - 2 * SidePadding, height() - 2 * VerticalPadding));
    if(side <= 2 * BodyInset + 1) return;

    const QRectF outer((width() - side + 1) / 2.0, (height() - side + 1) / 2.0, side - 1.0, side - 1.0); //留出约 1px 防止抗锯齿边缘被控件边界裁掉
    const QRectF orbRect = outer.adjusted(BodyInset, BodyInset, -BodyInset, -BodyInset);
    const qreal dpr = devicePixelRatioF();
    const QWidget* panel = parentWidget() ? parentWidget() : this;
    const QColor background = panel->palette().color(panel->backgroundRole());
    //一、外层圆弧++++++++++++++++++++++++++++++++++++++++++++
    paintSoftRing(p, outer, _color, ringOpacity(_color, background), _ringAngle, dpr);

    //二、球体向下的柔和外投影：先画，压在环和球下面 ————> 相当于一层地上的影子++++++++++++++++++++++++++++++++++++++++++++
    if(_shadowLayer.isNull() || _shadowRect != orbRect || _shadowSize != size() || _shadowColor != _color || !qFuzzyCompare(_shadowDpr, dpr)){
        _shadowLayer = renderBodyShadow(size(), orbRect, _color, dpr);
        _shadowRect = orbRect;
        _shadowSize = size();
        _shadowColor = _color;
        _shadowDpr = dpr;
    }
    p.drawImage(QPointF(), _shadowLayer);
    //三、球体++++++++++++++++++++++++++++++++++++++++++++
    QPainterPath bodyPath;
    const qreal cornerRadius = orbRect.width() * CornerRatio;
    bodyPath.addRoundedRect(orbRect, cornerRadius, cornerRadius, Qt::AbsoluteSize);

    p.save();
    p.setPen(Qt::NoPen);

    paintSphere(p, bodyPath, orbRect);

    p.restore();
}

// void ColorOrb::paintEvent(QPaintEvent*){
//     QPainter p(this);
//     p.setRenderHint(QPainter::Antialiasing);

//     // 不依赖父布局的宽高比，始终在控件里画一个正方形
//     const qreal side = qMin(width(), height());
//     const QRectF outer((width() - side) / 2.0 + 0.5,
//                        (height() - side) / 2.0 + 0.5,
//                        side - 1.0, side - 1.0);

//     const QRectF ringInner = outer.adjusted(4, 4, -4, -4);
//     const QRectF orbRect = outer.adjusted(13, 13, -13, -13);


//     //一、球体向下的柔和外投影：先画，压在环和球下面 ————> 相当于一层地上的影子++++++++++++++++++++++++++++++++++++++++++++
//     {
//         QRadialGradient shadow(QPointF(0, 0), outer.width() * 0.38);

//         QColor sc = _color;
//         sc.setAlpha(68);

//         shadow.setColorAt(0.0, sc);
//         shadow.setColorAt(0.55,
//                           QColor(sc.red(), sc.green(), sc.blue(), 26));
//         shadow.setColorAt(1.0, Qt::transparent);

//         p.save();
//         p.translate(outer.center() + QPointF(0, 8));
//         p.scale(1.10, 0.58);
//         p.setPen(Qt::NoPen);
//         p.setBrush(shadow);
//         p.drawEllipse(QPointF(0, 0),
//                       outer.width() * 0.38,
//                       outer.width() * 0.38);
//         p.restore();
//     }
//     //二、外层圆弧++++++++++++++++++++++++++++++++++++++++++++
//     //① 旋转的 conic 渐变
//     QConicalGradient ring(outer.center(), _ringAngle);
//     QColor ringColor = _color;
//     ringColor.setAlpha(230);
//         // _ringAngle：其实角度，即从圆哪个角度开始画渐变（渐变是从0.00-1.00，即0-360度 ————> 相当于画一个渐变圆）
//             //    ————> 如果+_ringAngle变相相当于对渐变圆进行旋转
//     ring.setColorAt(0.00, Qt::transparent);
//     ring.setColorAt(0.30, Qt::transparent);
//     ring.setColorAt(0.46, ringColor);          //0.30 - 0.42 大约108-165.5度进行从transparent-_color的颜色渐变
//     ring.setColorAt(0.62, Qt::transparent);
//     ring.setColorAt(0.76, Qt::transparent);
//     ring.setColorAt(0.90, ringColor);
//     ring.setColorAt(1.00, Qt::transparent);

//     // ② 圆环路径：外圆 - 内圆
//     QPainterPath annulus;       //主路径
//     annulus.setFillRule(Qt::OddEvenFill);   // 由于一个主路径有多条子路径，分割出不同的区域，因此对于各个区域的颜色填充有对应的策略
//                                                 //Qt::OddEvenFill ————> 从区域内任意一点向外射线，统计射线穿过相交的点数，奇数填充，偶数不填充
//                                                     // therefore 外圆外部：0 不填充 外圆内，内圆外：1 填充 内圆内：2 不填充 ————> 只留下圆环区域
//     annulus.addEllipse(outer);      //子路径1
//     annulus.addEllipse(ringInner);  //子路径2
//     /*outer
//         ┌─────────────────────┐
//         │                     │
//         │      ringInner      │
//         │        ┌─────┐      │
//         │        │     │      │
//         │        │     │      │
//         │        └─────┘      │
//         │                     │
//         └─────────────────────┘*/
//     p.save();
//     p.setOpacity(0.90);
//     p.fillPath(annulus, ring);  //只是一次调用填充，后面各个区域想怎么画怎么画
//     p.restore();

//     //三、球体
//     const qreal cornerRadius =
//         qMin(orbRect.width(), orbRect.height()) * 0.28;

//     QPainterPath bodyPath;
//     bodyPath.addRoundedRect(
//         orbRect,
//         cornerRadius,
//         cornerRadius,
//         Qt::AbsoluteSize);

//     p.save();
//     p.setPen(Qt::NoPen);

//         //1、球体底色++++++++++++
//         p.fillPath(bodyPath, QBrush(_color));

//         //2、球内底部暗部：只压底部约 30%++++++++++++ ————> 只有球体内部、70% 以下的部分会被逐渐压暗。
//         /* QLinearGradient(x1, y1, x2, y2)
//            这里四个参数是两个点：
//                P1 = (0, orbRect.top() + orbRect.height() * 0.70)
//                P2 = (0, orbRect.bottom())

//            P1 在球体 70% 高度处，颜色透明；
//            P2 在球体底部，颜色为黑色 alpha=40；
//            中间从透明渐变到黑色。

//            x1 和 x2 都是 0，所以是纯垂直渐变；
//            只压暗球体底部，不形成一个大黑圆。 */
//         QLinearGradient innerShade(
//             0, orbRect.top() + orbRect.height() * 0.70,
//             0, orbRect.bottom());

//         innerShade.setColorAt(0.0, Qt::transparent);
//         innerShade.setColorAt(1.0, QColor(0, 0, 0, 40));

//         p.fillPath(bodyPath, QBrush(innerShade));

//         //3、左上高光：半径 0.44W，透明停止点 1.0++++++++++
//         QRadialGradient highlight(
//             orbRect.topLeft() + QPointF(orbRect.width() * 0.32,
//                                         orbRect.height() * 0.28),
//             orbRect.width() * 0.44);
//         /*RadialGradient(center, radius);
//             center：高光最亮的中心点；
//             radius：高光从中心向外扩散到多远。
//         它按距离圆心的远近决定颜色：
//             距离 0        → 最亮
//             距离 0.44 R   → 完全透明
//             距离 > 0.44R  → 保持最后的透明色*/
//         highlight.setColorAt(0.0, QColor(255, 255, 255, 165));
//         highlight.setColorAt(0.55, QColor(255, 255, 255, 48));
//         highlight.setColorAt(1.0, Qt::transparent);

//         p.fillPath(bodyPath, QBrush(highlight));

//     p.restore();
// }