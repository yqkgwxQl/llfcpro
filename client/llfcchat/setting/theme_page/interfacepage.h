#ifndef INTERFACEPAGE_H
#define INTERFACEPAGE_H

#include <QWidget>

class CtrAlphaAndBlurWid;
namespace Ui {
class InterfacePage;
}

namespace{
struct BoxItem{
    QString iconPath_;
    QString description_;
    QString surfaceKey_;
    CtrAlphaAndBlurWid* item_;
};

struct BoxMainItem{
    QString iconPath_;
    QString description_;
    QMap<QString, CtrAlphaAndBlurWid*> key_to_item_;
    CtrAlphaAndBlurWid* mainItem_;
};
}

class InterfacePage : public QWidget
{
    Q_OBJECT

public:
    explicit InterfacePage(QWidget *parent = nullptr);
    ~InterfacePage();

private:
    Ui::InterfacePage *ui;
    QVector<BoxItem> _BoxItems;
    QVector<BoxMainItem> _BoxMainItems;
};

#endif // INTERFACEPAGE_H
