#ifndef NOTIFICATIONPAGE_H
#define NOTIFICATIONPAGE_H

#include <QDialog>

namespace Ui {
class NotificationPage;
}

class NotificationPage : public QDialog
{
    Q_OBJECT

public:
    explicit NotificationPage(QWidget *parent = nullptr);
    ~NotificationPage();

private:
    Ui::NotificationPage *ui;
};

#endif // NOTIFICATIONPAGE_H
