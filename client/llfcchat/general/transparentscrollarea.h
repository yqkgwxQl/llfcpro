#ifndef TRANSPARENTSCROLLAREA_H
#define TRANSPARENTSCROLLAREA_H

#include <QObject>
#include <QScrollArea>

class TransparentScrollArea : public QScrollArea
{
    Q_OBJECT
public:
    explicit TransparentScrollArea(QWidget* parent = nullptr);
protected:
    virtual void showEvent(QShowEvent *event)override;
    virtual void enterEvent(QEnterEvent *event)override;
    virtual void leaveEvent(QEvent *event)override;
};

#endif // TRANSPARENTSCROLLAREA_H
