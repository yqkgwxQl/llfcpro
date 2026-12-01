#ifndef NOTIFICATIONSPAGE_H
#define NOTIFICATIONSPAGE_H

#include <QWidget>

namespace Ui {
class NotificationsPage;
}

class NotificationsPage : public QWidget
{
    Q_OBJECT

public:
    explicit NotificationsPage(QWidget *parent = nullptr);
    ~NotificationsPage();

private:
    Ui::NotificationsPage *ui;
};

#endif // NOTIFICATIONSPAGE_H
