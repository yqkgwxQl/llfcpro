#include "accountandstoragepage.h"
#include "ui_accountandstoragepage.h"
#include <QScrollBar>
#include "usermgr.h"

AccountAndStoragePage::AccountAndStoragePage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AccountAndStoragePage)
{
    ui->setupUi(this);

    const auto& user_mgr = UserMgr::GetInstance();
    ui->account_info_wid->setInfo(user_mgr->GetIcon(), user_mgr->GetName(), QString::number(user_mgr->GetUid()));
}

AccountAndStoragePage::~AccountAndStoragePage()
{
    delete ui;
}
