#include "colororb.h"
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>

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
void ColorOrb::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // 不依赖父布局的宽高比，始终在控件里画一个正方形
    const qreal side = qMin(width(), height());
    const QRectF outer((width() - side) / 2.0 + 0.5,
                       (height() - side) / 2.0 + 0.5,
                       side - 1.0, side - 1.0);

    const QRectF ringInner = outer.adjusted(4, 4, -4, -4);
    const QRectF orbRect = outer.adjusted(13, 13, -13, -13);

        //---------------这里可以查看图片"llfcchatpro\docs\some_img_resolve\color_orb.png"，进行理解
    //一、球体向下的柔和外投影：先画，压在环和球下面 ————> 相当于一层地上的影子++++++++++++++++++++++++++++++++++++++++++++
    {
        QRadialGradient shadow(QPointF(0, 0), outer.width() * 0.38);

        QColor sc = _color;
        sc.setAlpha(68);

        shadow.setColorAt(0.0, sc);
        shadow.setColorAt(0.55,
                          QColor(sc.red(), sc.green(), sc.blue(), 26));
        shadow.setColorAt(1.0, Qt::transparent);

        p.save();
        p.translate(outer.center() + QPointF(0, 8));
        p.scale(1.10, 0.58);
        p.setPen(Qt::NoPen);
        p.setBrush(shadow);
        p.drawEllipse(QPointF(0, 0),
                      outer.width() * 0.38,
                      outer.width() * 0.38);
        p.restore();
    }
    //二、外层圆弧++++++++++++++++++++++++++++++++++++++++++++
    //① 旋转的 conic 渐变
    QConicalGradient ring(outer.center(), _ringAngle);
    QColor ringColor = _color;
    ringColor.setAlpha(230);
        // _ringAngle：其实角度，即从圆哪个角度开始画渐变（渐变是从0.00-1.00，即0-360度 ————> 相当于画一个渐变圆）
            //    ————> 如果+_ringAngle变相相当于对渐变圆进行旋转
    ring.setColorAt(0.00, Qt::transparent);
    ring.setColorAt(0.30, Qt::transparent);
    ring.setColorAt(0.46, ringColor);          //0.30 - 0.42 大约108-165.5度进行从transparent-_color的颜色渐变
    ring.setColorAt(0.62, Qt::transparent);
    ring.setColorAt(0.76, Qt::transparent);
    ring.setColorAt(0.90, ringColor);
    ring.setColorAt(1.00, Qt::transparent);

    // ② 圆环路径：外圆 - 内圆
    QPainterPath annulus;       //主路径
    annulus.setFillRule(Qt::OddEvenFill);   // 由于一个主路径有多条子路径，分割出不同的区域，因此对于各个区域的颜色填充有对应的策略
                                                //Qt::OddEvenFill ————> 从区域内任意一点向外射线，统计射线穿过相交的点数，奇数填充，偶数不填充
                                                    // therefore 外圆外部：0 不填充 外圆内，内圆外：1 填充 内圆内：2 不填充 ————> 只留下圆环区域
    annulus.addEllipse(outer);      //子路径1
    annulus.addEllipse(ringInner);  //子路径2
    /*outer
        ┌─────────────────────┐
        │                     │
        │      ringInner      │
        │        ┌─────┐      │
        │        │     │      │
        │        │     │      │
        │        └─────┘      │
        │                     │
        └─────────────────────┘*/
    p.save();
    p.setOpacity(0.90);
    p.fillPath(annulus, ring);  //只是一次调用填充，后面各个区域想怎么画怎么画
    p.restore();

    //三、球体
    const qreal cornerRadius =
        qMin(orbRect.width(), orbRect.height()) * 0.28;

    QPainterPath bodyPath;
    bodyPath.addRoundedRect(
        orbRect,
        cornerRadius,
        cornerRadius,
        Qt::AbsoluteSize);

    p.save();
    p.setPen(Qt::NoPen);

        //1、球体底色++++++++++++
        p.fillPath(bodyPath, QBrush(_color));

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

        p.fillPath(bodyPath, QBrush(innerShade));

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

        p.fillPath(bodyPath, QBrush(highlight));

    p.restore();
}