#include "toggleswitch.h"
#include <QPainter>
#include "../theme/ThemeManager.h"

ToggleSwitch::ToggleSwitch(QWidget* parent)
    :QAbstractButton(parent){
    setCheckable(true);
    setFixedSize(44, 24);

    _anim = new QPropertyAnimation(this, "knobPos", this);  //这个anim会更改knobPos的值
    _anim->setDuration(140);
    _anim->setEasingCurve(QEasingCurve::OutCubic);  //设置缓和曲线(缓和曲线::三次缓出 ——> 1 - (1 - t)^3 先快后慢)
}


void ToggleSwitch::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal h = height();
    const QRectF track(0, 0, width(), h);
    const qreal radius = h / 2.0;

    // 轨道：关=灰，开=主题绿
    const ThemeTokens manager_tokens = ThemeManager::GetInstance()->tokens();
    QColor trackColor = isChecked() ? QColor(manager_tokens.accentFill) : QColor(manager_tokens.border);
    p.setPen(Qt::NoPen);    //不画边框，只填色
    p.setBrush(trackColor);
    p.drawRoundedRect(track, radius, radius);

    // 圆点：白色，位置随 _pos 插值    详细解析见："llfcchatpro\docs\some_img_resolve\toggle_switch_resolve.png"
    const qreal d = h - 4;                       // 圆点直径
    const qreal x = 2 + _pos * (width() - d - 4);
    p.setBrush(QColor(manager_tokens.onAccent));
    p.drawEllipse(QRectF(x, 2, d, d));
}

// 状态已改变 → 做动画（用户点击、setChecked 都会走到这里）
void ToggleSwitch::checkStateSet(){
    const qreal target = isChecked() ? 1.0 : 0.0;

    // 状态没变（setChecked 传了相同值也会进这里）
    // qFuzzyCompare(a, b) 是按相对误差比较的：当两个值都接近 0 时，min(|a|,|b|) 接近 0，判断就不可靠（Qt 文档明确说 qFuzzyCompare(0, 0) 行为不确定）。两边各 +1 后变成 1.0~2.0，相对比较就正常了。
    if (qFuzzyCompare(_pos + 1.0, target + 1.0))
        return;

    // 控件不可见时直接就位
        //构造期/隐藏时不要播动画，直接就位
    if (!isVisible()) {
        setKnobPos(target);
        return;
    }

    _anim->stop();
    _anim->setStartValue(_pos);
    _anim->setEndValue(target);
    _anim->start();     //这里不用update，因为_anim会修改property(knobPos)的值
    /*procedure：
        QPropertyAnimation 每帧（约 16ms）
          → setProperty("knobPos", t)
            → moc 查属性表，找到 WRITE 指定的函数
              → ToggleSwitch::setKnobPos(t)
                → _pos = t
                → update()          ← 真正触发重绘的是这一行
                  → 投递 paint 事件
                    → paintEvent 用新的 _pos 画圆点
    */
}

void ToggleSwitch::nextCheckState(){
    // 默认实现就是 setChecked(!isChecked())；
    QAbstractButton::nextCheckState();
}

void ToggleSwitch::setKnobPos(qreal p){
    if(_pos == p)
        return;
    qreal new_pos = qBound(0.0, p, 1.0);
    _pos = new_pos;
    update();
}