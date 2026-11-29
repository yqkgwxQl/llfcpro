#ifndef ACCOUNTANDSTORAGEPAGE_H
#define ACCOUNTANDSTORAGEPAGE_H

#include <QDialog>

namespace Ui {
class AccountAndStoragePage;
}

class AccountAndStoragePage : public QDialog
{
    Q_OBJECT

public:
    explicit AccountAndStoragePage(QWidget *parent = nullptr);
    ~AccountAndStoragePage();

private:
    Ui::AccountAndStoragePage *ui;
};

#endif // ACCOUNTANDSTORAGEPAGE_H
