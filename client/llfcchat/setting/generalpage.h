#ifndef GENERALPAGE_H
#define GENERALPAGE_H

#include <QDialog>

namespace Ui {
class GeneralPage;
}

class GeneralPage : public QDialog
{
    Q_OBJECT

public:
    explicit GeneralPage(QWidget *parent = nullptr);
    ~GeneralPage();

private:
    Ui::GeneralPage *ui;
};

#endif // GENERALPAGE_H
