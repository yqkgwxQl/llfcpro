#ifndef INTERFACEPAGE_H
#define INTERFACEPAGE_H

#include <QWidget>

class CtrAlphaAndBlurWid;
class Ctr2OpacityAndBlurWid;
namespace Ui {
class InterfacePage;
}

namespace{
struct BoxItem{
    QString iconPath_;
    QString description_;
    QString surfaceKey_;
    Ctr2OpacityAndBlurWid* item_;
};

struct BoxMainItem{
    QString iconPath_;
    QString description_;
    QString surfaceKey_;
    CtrAlphaAndBlurWid* mainItem_;
    QVector<BoxItem> subItems_;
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
    QVector<BoxMainItem> _BoxMainItems;
};

#endif // INTERFACEPAGE_H
