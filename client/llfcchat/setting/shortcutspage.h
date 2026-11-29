#ifndef SHORTCUTSPAGE_H
#define SHORTCUTSPAGE_H

#include <QDialog>

namespace Ui {
class ShortCutsPage;
}

class ShortCutsPage : public QDialog
{
    Q_OBJECT

public:
    explicit ShortCutsPage(QWidget *parent = nullptr);
    ~ShortCutsPage();

private:
    Ui::ShortCutsPage *ui;
};

#endif // SHORTCUTSPAGE_H
