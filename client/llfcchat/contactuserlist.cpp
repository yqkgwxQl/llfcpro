#include "contactuserlist.h"
#include "global.h"
#include "listitembase.h"
// #include "grouptipitem.h"
#include "conuseritem.h"
#include <QRandomGenerator>
#include "tcpmgr.h"
#include "usermgr.h"
#include <QTimer>
#include <QCoreApplication>
#include "grouptipitem.h"
#include <QWheelEvent>
#include <QScrollBar>
#include "userdata.h"
#include <QStyledItemDelegate>
#include <QPainter>

namespace{
    constexpr int GroupTipRole = Qt::UserRole + 100; //用 +100 是为了避开项目里可能已经用掉的 Qt::UserRole；更稳妥可以写 Qt::UserRole + 100
class GroupTipDelegate : public QStyledItemDelegate{
public:
    GroupTipDelegate(QObject* parent = nullptr)
        :QStyledItemDelegate(parent){
    }
protected:
    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override{
        QStyleOptionViewItem opt(option);

        if (index.data(GroupTipRole).toBool()) {
            // 分组项：不要 hover / selected / focus 的视觉
            opt.state &= ~(QStyle::State_MouseOver
                           | QStyle::State_Selected
                           | QStyle::State_HasFocus);
        }

        QStyledItemDelegate::paint(painter, opt, index);
    }
};
/*
QListWidget 的绘制流程大致是：
    QListWidget::paintEvent
      → 对每个 item 调 delegate->paint(painter, option, index)
          → QStyledItemDelegate::paint
              → QStyle::drawControl(CE_ItemViewItem, option)
                  → QStyleSheetStyle 根据 option.state 匹配 QSS
*/
};
ContactUserList::ContactUserList(QWidget *parent)
{
    Q_UNUSED(parent);
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    this->setItemDelegate(new GroupTipDelegate(this));
    // 关掉 viewport 的白底（QSS 管不到 viewport），否则壁纸模式下 #con_user_list
    // 设成 transparent 也会被这层白盖住。自包含：由列表自己负责，不依赖调用方。
    this->viewport()->setAutoFillBackground(false);
    // 安装事件过滤器
    this->viewport()->installEventFilter(this);

    //模拟从数据库或者后端传输过来的数据,进行列表加载
    addContactUserList();
    //连接点击的信号和槽
    connect(this, &QListWidget::itemClicked, this, &ContactUserList::slot_item_clicked);
    //链接对端同意认证后通知的信号
   connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_add_auth_friend,this,
           &ContactUserList::slot_add_auth_friend);
    //链接自己点击同意认证后界面刷新
   connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_auth_rsp,this,
           &ContactUserList::slot_auth_rsp);
}

void ContactUserList::ShowRedPoint(bool bshow /*= true*/)
{
    _add_friend_item->ShowRedPoint(bshow);
}

void ContactUserList::addContactUserList()
{
    auto * groupTip = new GroupTipItem();
    QListWidgetItem *item = new QListWidgetItem;
    item->setSizeHint(groupTip->sizeHint());
    item->setData(GroupTipRole, true);
    item->setFlags(Qt::NoItemFlags);
    this->addItem(item);
    this->setItemWidget(item, groupTip);        //把groupTip贴到item上（注意：所有权转移：QListWidget 会成为 groupTip 的父对象，
    // 列表销毁时自动 delete 它。你不需要（也不应该）自己 delete。一行只能贴一个 widget：重复调用会删掉上一个
    groupTip->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    _add_friend_item = new ConUserItem();
    _add_friend_item->SetInfo(0,tr("新的朋友"),":/res/add_friend.png");
    _add_friend_item->SetItemType(ListItemType::APPLY_FRIEND_ITEM);

    QListWidgetItem *add_item = new QListWidgetItem;
    //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
    add_item->setSizeHint(_add_friend_item->sizeHint());
    this->addItem(add_item);
    this->setItemWidget(add_item, _add_friend_item);

    auto * groupCon = new GroupTipItem();
    groupCon->SetGroupTip(tr("联系人"));
    _groupitem = new QListWidgetItem;
    _groupitem->setSizeHint(groupCon->sizeHint());
    _groupitem->setData(GroupTipRole, true);
    this->addItem(_groupitem);
    this->setItemWidget(_groupitem, groupCon);
    _groupitem->setFlags(Qt::NoItemFlags);
    groupCon->setAttribute(Qt::WA_TransparentForMouseEvents, true);

    // 创建QListWidgetItem，并设置自定义的widget
    for(int i = 0; i < 13; i++){
        int randomValue = QRandomGenerator::global()->bounded(100); // 生成0到99之间的随机整数
        int head_i = randomValue%heads.size();
        int name_i = randomValue%names.size();

        auto *con_user_wid = new ConUserItem();   // objectName 已在构造函数里统一设置
        con_user_wid->SetInfo(0,names[name_i], heads[head_i]);
        QListWidgetItem *item = new QListWidgetItem;
        //qDebug()<<"chat_user_wid sizeHint is " << chat_user_wid->sizeHint();
        item->setSizeHint(con_user_wid->sizeHint());
        this->addItem(item);
        this->setItemWidget(item, con_user_wid);
    }
}

bool ContactUserList::eventFilter(QObject *watched, QEvent *event)
{
    // 检查事件是否是鼠标悬浮进入或离开
    if (watched == this->viewport()) {
        if (event->type() == QEvent::Enter) {
            // 鼠标悬浮，显示滚动条
            this->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        } else if (event->type() == QEvent::Leave) {
            // 鼠标离开，隐藏滚动条
            this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        }
    }

    // 检查事件是否是鼠标滚轮事件
    if (watched == this->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
        int numDegrees = wheelEvent->angleDelta().y() / 8;
        int numSteps = numDegrees / 15; // 计算滚动步数

        // 设置滚动幅度
        this->verticalScrollBar()->setValue(this->verticalScrollBar()->value() - numSteps);

        // 检查是否滚动到底部
        QScrollBar *scrollBar = this->verticalScrollBar();
        int maxScrollValue = scrollBar->maximum();
        int currentValue = scrollBar->value();
        //int pageSize = 10; // 每页加载的联系人数量

        if (maxScrollValue - currentValue <= 0) {
            // 滚动到底部，加载新的联系人
            qDebug()<<"load more contact user";
            //发送信号通知聊天界面加载更多聊天内容
            emit sig_loading_contact_user();
        }

        return true; // 停止事件传递
    }

    return QListWidget::eventFilter(watched, event);

}

void ContactUserList::slot_item_clicked(QListWidgetItem *item)
{
    QWidget *widget = this->itemWidget(item); // 获取自定义widget对象
    if(!widget){
        qDebug()<< "slot item clicked widget is nullptr";
        return;
    }

    // 对自定义widget进行操作， 将item 转化为基类ListItemBase
    ListItemBase *customItem = qobject_cast<ListItemBase*>(widget);
    if(!customItem){
        qDebug()<< "slot item clicked widget is nullptr";
        return;
    }

    auto itemType = customItem->GetItemType();
    if(itemType == ListItemType::INVALID_ITEM
        || itemType == ListItemType::GROUP_TIP_ITEM){
        qDebug()<< "slot invalid item clicked ";
        return;
    }

    if(itemType == ListItemType::APPLY_FRIEND_ITEM){

        // 创建对话框，提示用户
        qDebug()<< "apply friend item clicked ";
        //跳转到好友申请界面
        emit sig_switch_apply_friend_page();
        return;
    }

    if(itemType == ListItemType::CONTACT_USER_ITEM){
        // 创建对话框，提示用户
        qDebug()<< "contact user item clicked ";
        //跳转到好友申请界面
        emit sig_switch_friend_info_page();
        return;
    }
}

void ContactUserList::slot_add_auth_friend(std::shared_ptr<AuthInfo> auth_info){
    qDebug() << "slot_add_auth_firend called";

    bool isHasFriend = UserMgr::GetInstance()->AreadyFriend(auth_info->_uid);
    if(isHasFriend){
        qDebug() << "[ContactUserList::slot_add_auth_friend]:has friend, not need add_auth_friend";
        return;
    }
    auto* con_user_wid = new ConUserItem();
    con_user_wid->SetInfo(auth_info);
    QListWidgetItem* item = new QListWidgetItem;
    item->setSizeHint(con_user_wid->sizeHint());

    //获取 groupitem的索引
    int index = this->row(_groupitem);
    this->insertItem(index + 1,item);
    this->setItemWidget(item,con_user_wid);
}

void ContactUserList::slot_auth_rsp(std::shared_ptr<AuthRsp> auth_rsp){
    qDebug() << "slot_auth_rsp called";

    // bool isHasFriend = UserMgr::GetInstance()->AreadyFriend(auth_rsp->_uid);
    // if(isHasFriend){
    //     qDebug() << "[ContactUserList::slot_auth_rsp]:has friend, not need add_auth_friend";
    //     return;
    // }
    auto* con_user_wid = new ConUserItem();
    con_user_wid->SetInfo(auth_rsp);
    QListWidgetItem* item = new QListWidgetItem;
    item->setSizeHint(con_user_wid->sizeHint());

        //获取 groupitem的索引
    int index = this->row(_groupitem);
    this->insertItem(index + 1,item);
    this->setItemWidget(item,con_user_wid);
    //取消红点显示
    this->ShowRedPoint(false);
}