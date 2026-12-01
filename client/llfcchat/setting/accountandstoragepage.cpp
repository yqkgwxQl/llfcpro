#include "accountandstoragepage.h"
#include "ui_accountandstoragepage.h"
#include <QScrollBar>
#include "usermgr.h"

AccountAndStoragePage::AccountAndStoragePage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AccountAndStoragePage)
{
    ui->setupUi(this);
        //这句是没用的，scrollArea里的viewport()才占很大部分，剩下的根本占不了多大地方
    // ui->scrollArea->setAutoFillBackground(false);
    ui->scrollArea->viewport()->setAutoFillBackground(false);
    //每个scrollArea的widget 都需要设置setAutoFillBackground(false);
    if (ui->scrollArea->widget())
        ui->scrollArea->widget()->setAutoFillBackground(false);
    /*
    QScrollArea::setWidget() 会把内容控件的 autoFillBackground 设为 true。这时控件会：
        1.先用调色板 Base（白）刷一遍底；
        2.再走 QSS 的 background。
    也就是说，QSS 的透明是在“白底之上”再画透明，白底仍然存在
    */
    ui->scrollArea->horizontalScrollBar()->setHidden(true);
    ui->scrollArea->verticalScrollBar()->setHidden(true);
        //这里不用写：因为qss里已经设置为: border: none
    // ui->scrollArea->setFrameShape(QFrame::NoFrame);

    const auto& user_mgr = UserMgr::GetInstance();
    ui->account_info_wid->setInfo(user_mgr->GetIcon(), user_mgr->GetName(), QString::number(user_mgr->GetUid()));
}

AccountAndStoragePage::~AccountAndStoragePage()
{
    delete ui;
}

bool AccountAndStoragePage::eventFilter(QObject* object, QEvent* event){
    if(object == ui->scrollArea && event->type() == QEvent::Enter){
        ui->scrollArea->verticalScrollBar()->setHidden(false);
    }else if(object == ui->scrollArea && event->type() == QEvent::Leave){
         ui->scrollArea->verticalScrollBar()->setHidden(true);
    }
    return QDialog::eventFilter(object, event);
}
