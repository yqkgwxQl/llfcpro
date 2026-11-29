#ifndef ABOUTLLFCCHATPAGE_H
#define ABOUTLLFCCHATPAGE_H

#include <QDialog>

namespace Ui {
class AboutllfcchatPage;
}

class AboutllfcchatPage : public QDialog
{
    Q_OBJECT

public:
    explicit AboutllfcchatPage(QWidget *parent = nullptr);
    ~AboutllfcchatPage();

private:
    Ui::AboutllfcchatPage *ui;
};

#endif // ABOUTLLFCCHATPAGE_H
