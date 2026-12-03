#ifndef RINGSLIDER_H
#define RINGSLIDER_H

#include <QObject>
#include <QSlider>

class RingSlider : public QSlider
{
    Q_OBJECT
public:
    explicit RingSlider(QWidget* parent = nullptr);
    explicit RingSlider(Qt::Orientation orientation, QWidget* parent = nullptr);
    qreal percent() const;
    void  setPercent(qreal p);          // 自动 clamp + setValue（会发 valueChanged）
    int   pixelForValue(int value)const;
    int   valueForPixel(int px)const;
    QPoint handleCenter() const;
protected:
    virtual QSize sizeHint() const override;
    virtual QSize minimumSizeHint() const override;
    virtual void paintEvent(QPaintEvent*)override;
    virtual void mousePressEvent(QMouseEvent*) override;
    virtual void mouseMoveEvent(QMouseEvent*) override;
    virtual void mouseReleaseEvent(QMouseEvent*) override;
private:
    QRect trackRect()const;
    int   valueFromX(int x) const;

    bool  _dragging = false;
    int _diameter = 16;   // 圆环直径
    int _trackH   = 4;    // 轨道粗细
};

#endif // RINGSLIDER_H
