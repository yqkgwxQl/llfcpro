#include "accountandstoragepage.h"
#include "ui_accountandstoragepage.h"

AccountAndStoragePage::AccountAndStoragePage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AccountAndStoragePage)
{
    ui->setupUi(this);
}

AccountAndStoragePage::~AccountAndStoragePage()
{
    delete ui;
}
