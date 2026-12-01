#ifndef THEMEPAGE_H
#define THEMEPAGE_H

#include <QWidget>

class IconTextCard;
namespace{
struct TopBarEntry{
    QString _lableName;
    QString _description;
    // QString _subDescription;
    IconTextCard* _item;
    QWidget* _page;
};
}
namespace Ui {
class ThemePage;
}

class ThemePage : public QWidget
{
    Q_OBJECT

public:
    explicit ThemePage(QWidget *parent = nullptr);
    ~ThemePage();

private:
    Ui::ThemePage *ui;
    QVector<TopBarEntry> _entries;
    IconTextCard* _curTopBarItem;
};

#endif // THEMEPAGE_H
