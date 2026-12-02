#ifndef ICONTEXT2CARD_H
#define ICONTEXT2CARD_H

#include <QWidget>
#include "clickablewidget.h"
namespace Ui {
class IconText2Card;
}

class IconText2Card : public ClickableWidget
{
    Q_OBJECT

public:
    explicit IconText2Card(QWidget *parent = nullptr);
    ~IconText2Card();
    void setInfo(QString icon_path, QString text, QString sub_text, QSize icon_size = QSize());
    void setIcon(QString icon_path, QSize icon_size = QSize());
    void setText(QString text);
    void setSubText(QString sub_text);
private:
    Ui::IconText2Card *ui;
};

#endif // ICONTEXT2CARD_H
