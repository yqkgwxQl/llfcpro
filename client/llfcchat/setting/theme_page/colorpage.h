#ifndef COLORPAGE_H
#define COLORPAGE_H

#include <QWidget>

class IconTextCard;
namespace{
struct ColorPageItem{
    QString _iconPath;
    QString _description;
    IconTextCard* _item;
};
}
namespace Ui {
class ColorPage;
}

class ColorPage : public QWidget
{
    Q_OBJECT

public:
    explicit ColorPage(QWidget *parent = nullptr);
    ~ColorPage();

private:
    QVector<ColorPageItem> _entries;

    Ui::ColorPage *ui;
};

#endif // COLORPAGE_H
