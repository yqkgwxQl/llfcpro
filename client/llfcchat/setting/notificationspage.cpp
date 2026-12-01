#include "notificationspage.h"
#include "ui_notificationspage.h"

NotificationsPage::NotificationsPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::NotificationsPage)
{
    ui->setupUi(this);
}

NotificationsPage::~NotificationsPage()
{
    delete ui;
}
