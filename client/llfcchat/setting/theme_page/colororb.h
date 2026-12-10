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
    qreal ringOpacity(const QColor& accent, const QColor& background);
    void paintSoftRing(QPainter& painter, const QRectF& outer, QColor color, qreal opacity, qreal angle,  qreal dpr);
    QImage renderBodyShadow(const QSize& size, const QRectF& body, QColor color, qreal dpr);    //size：是原图尺寸，为了画阴影
    void paintSphere(QPainter& painter, const QPainterPath& bodyPath, const QRectF& orbRect);
signals:

protected:
    virtual void showEvent(QShowEvent*) override;
    virtual void hideEvent(QHideEvent*) override;
    virtual QSize sizeHint()const override;
    virtual void paintEvent(QPaintEvent*) override;
private:
    QColor _color;
    //阴影缓存
    QImage _shadowLayer = QImage();
    QRectF _shadowRect = QRectF();
    QSize _shadowSize = QSize();
    QColor _shadowColor = QColor();
    qreal _shadowDpr = 0.0;

    qreal _ringAngle = 0.0;
    QPropertyAnimation* _ringAnim = nullptr;
};

#endif // COLORORB_H
