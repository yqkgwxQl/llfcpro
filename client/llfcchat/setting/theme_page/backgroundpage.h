#ifndef BACKGROUNDPAGE_H
#define BACKGROUNDPAGE_H

#include <QWidget>
#include "global.h"

class IconTextCard;
class ClickableLabel;
namespace Ui {
class BackgroundPage;
}
namespace{
struct IconTextItem{
    QString _iconPath;
    QString _description;
    IconTextCard* _item;
};

struct LabelItem{
    QString _labelName;
    ClickableLabel* _item;
    WallpaperLayoutMode _mode;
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
    QVector<LabelItem> _labelItems;
};

#endif // BACKGROUNDPAGE_H
