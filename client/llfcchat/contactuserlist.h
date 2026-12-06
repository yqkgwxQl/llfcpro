#ifndef CONTACTUSERLIST_H
#define CONTACTUSERLIST_H
#include <QListWidget>
#include <QHash>

class ConUserItem;
class AuthInfo;
class AuthRsp;
class QResizeEvent;
class QShowEvent;
class QFrame;
class ContactUserList : public QListWidget
{
    Q_OBJECT
public:
    ContactUserList(QWidget *parent = nullptr);
    void ShowRedPoint(bool bshow = true);
protected:
    bool eventFilter(QObject *watched, QEvent *event)override ;
    void resizeEvent(QResizeEvent* event)override;
    void showEvent(QShowEvent* event)override;

private:
    void addContactUserList();
    void updateItemWidths();
    void addSeparator(QListWidgetItem* item);
    void updateSeparators();

public slots:
    void slot_item_clicked(QListWidgetItem *item);
    void slot_add_auth_friend(std::shared_ptr<AuthInfo>);
    void slot_auth_rsp(std::shared_ptr<AuthRsp>);
signals:
    void sig_loading_contact_user();
    void sig_switch_apply_friend_page();
    void sig_switch_friend_info_page();
private:
    ConUserItem* _add_friend_item;
    QListWidgetItem * _groupitem;
    QHash<QListWidgetItem*, QFrame*> _separators;
};

#endif // CONTACTUSERLIST_H
