#ifndef TOGGLESWITCH_H
#define TOGGLESWITCH_H

#include <QAbstractButton>
#include <QPropertyAnimation>

class ToggleSwitch : public QAbstractButton
{
    Q_OBJECT
    Q_PROPERTY(qreal  knobPos   READ knobPos   WRITE setKnobPos)
    /*          ↑类型  ↑属性名    ↑读函数           ↑写函数
    简单理解++++++++++++++++++++++++++++++++++++
      其实就是新增了一个property!!!!s
        部分                    含义
        qreal               属性类型（= double）
        knobPos             属性名（字符串形式，运行时用 "knobPos" 查找）
        READ knobPos        读属性时调用 qreal knobPos() const
        WRITE setKnobPos	写属性时调用 void setKnobPos(qreal)
    用法++++++++++++++++++++++++++++++++++++
        注册之后，就可以用字符串名字操作这个值：
            1) 通用读写（不依赖具体类型）
            obj->property("knobPos");              // 读
            obj->setProperty("knobPos", 0.5);      // 写 → 内部调 setKnobPos(0.5)

            2) 动画：QPropertyAnimation 就是靠属性名驱动的
            QPropertyAnimation anim(this, "knobPos");
            anim.setDuration(120);
            anim.setStartValue(0.0);
            anim.setEndValue(1.0);
            anim.start();

            3) QML 里可直接绑定（如果以后混用）
            Rectangle { x: toggle.knobPos * 20 }

            4) Qt Designer 的属性编辑器（自定义控件插件时）
*/
public:
    explicit ToggleSwitch(QWidget* parent = nullptr);
    QSize sizeHint()const override{return {44, 24};}
protected:
    virtual void paintEvent(QPaintEvent*) override;
    virtual void checkStateSet() override;       // setChecked 时触发动画
    virtual void nextCheckState() override;      // 按钮点击时自动调用，用来算出并切换到**下一个勾选状态**。
private:
    qreal knobPos()const{return _pos;};
    void setKnobPos(qreal p);
    qreal _pos = 0.0;                    // 0=关，1=开
    QPropertyAnimation* _anim;
};

#endif // TOGGLESWITCH_H
