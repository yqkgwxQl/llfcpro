#ifndef COLORORB_H
#define COLORORB_H

#include <QWidget>
#include <QPropertyAnimation>

class ColorOrb : public QWidget{
    Q_OBJECT
    Q_PROPERTY(qreal ringAngle READ ringAngle WRITE setRingAngle)
public:
    explicit ColorOrb(QWidget* parent = nullptr);

    qreal ringAngle()const{ return _ringAngle; }
    void setRingAngle(qreal angle){
        if(qFuzzyCompare(_ringAngle, angle))    // 浮点数的近似模糊
            return;
        _ringAngle = angle;
        update();
    }
    void setColor(const QColor& color){
        if (!color.isValid() || _color == color)
            return;
        _color = color;
        update();
    }
signals:

protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override;
    void hideEvent(QHideEvent*) override;
    virtual QSize sizeHint()const override;
private:
    QColor _color;

    qreal _ringAngle = 0.0;
    QPropertyAnimation* _ringAnim = nullptr;
};

#endif // COLORORB_H
