#include "shortcutspage.h"
#include "ui_shortcutspage.h"

ShortCutsPage::ShortCutsPage(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ShortCutsPage)
{
    ui->setupUi(this);
}

ShortCutsPage::~ShortCutsPage()
{
    delete ui;
}
