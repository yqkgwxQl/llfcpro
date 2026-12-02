#ifndef ICONTEXTCARD_H
#define ICONTEXTCARD_H

#include <QWidget>
#include "clickablewidget.h"

namespace Ui {
class IconTextCard;
}

class IconTextCard : public ClickableWidget
{
    Q_OBJECT

public:
    explicit IconTextCard(QWidget *parent = nullptr);
    ~IconTextCard();
    void setInfo(QString icon_path, QString text, QSize icon_size = QSize());
    void setIcon(QString icon_path, QSize icon_size = QSize());
    void setText(QString text);
private:
    Ui::IconTextCard *ui;
};

#endif // ICONTEXTCARD_H
