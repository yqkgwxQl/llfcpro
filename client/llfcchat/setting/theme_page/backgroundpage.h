#ifndef BACKGROUNDPAGE_H
#define BACKGROUNDPAGE_H

#include <QWidget>

class IconTextCard;
namespace Ui {
class BackgroundPage;
}
namespace{
struct IconTextItem{
    QString _iconPath;
    QString _description;
    IconTextCard* _item;
};
}

class BackgroundPage : public QWidget
{
    Q_OBJECT

public:
    explicit BackgroundPage(QWidget *parent = nullptr);
    ~BackgroundPage();

private:
    Ui::BackgroundPage *ui;
    QVector<IconTextItem> _entries;
    IconTextCard* _curTopBarItem;
};

#endif // BACKGROUNDPAGE_H
