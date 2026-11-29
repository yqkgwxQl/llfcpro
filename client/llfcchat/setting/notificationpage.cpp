#include "notificationpage.h"
#include "ui_notificationpage.h"

NotificationPage::NotificationPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::NotificationPage)
{
    ui->setupUi(this);
}

NotificationPage::~NotificationPage()
{
    delete ui;
}
