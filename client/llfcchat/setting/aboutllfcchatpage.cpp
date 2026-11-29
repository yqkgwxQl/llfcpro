#include "aboutllfcchatpage.h"
#include "ui_aboutllfcchatpage.h"

AboutllfcchatPage::AboutllfcchatPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AboutllfcchatPage)
{
    ui->setupUi(this);
}

AboutllfcchatPage::~AboutllfcchatPage()
{
    delete ui;
}
