#ifndef PLUGIONPAGE_H
#define PLUGIONPAGE_H

#include <QDialog>

namespace Ui {
class PlugionPage;
}

class PlugionPage : public QDialog
{
    Q_OBJECT

public:
    explicit PlugionPage(QWidget *parent = nullptr);
    ~PlugionPage();

private:
    Ui::PlugionPage *ui;
};

#endif // PLUGIONPAGE_H
