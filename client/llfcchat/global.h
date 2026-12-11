#ifndef GLOBAL_H
#define GLOBAL_H
#include <QWidget>
#include <functional>
#include "QStyle"       //样式类
#include <QtNetwork/QNetworkReply>
#include <QSize>
#include <QPoint>
#include <QImage>
#include <QVector>

extern std::function<void(QWidget*)> repolish;
/* 把 w 的左上角换算到 parent 的坐标系，再配上 w 自身的尺寸 —— 即 w 在 parent 里占的区域。
   返回值一律是【逻辑像素】；要变成物理像素请乘 devicePixelRatioF() 并四舍五入。
   返回空 QRect 表示"这次算不出来"：指针为空 / parent 不是 w 的祖先 / w 还没完成布局。
   调用时机：布局跑完之后（showEvent、resizeEvent 或更晚）。在构造函数里调拿到的是
   设计器里的默认几何，不是一个可用的区域。*/
QRect regionRect(const QWidget* parent, const QWidget* w);
/* 多个组件的外接矩形（并集）。任一子项算不出来则整体返回空；组件之间有间隙时，
   间隙也会被包含进结果里 —— 需要"贴合"而非"包住"时不要用它。*/
QRect regionRect(const QWidget* parent, const QVector<QWidget*>& ws);
extern QString gate_url_prefix;
extern std::function<QString(QString)> xorString;

enum TipErr{
    TIP_SUCCESS = 0,
    TIP_EMAIL_ERR = 1,
    TIP_PWD_ERR = 2,
    TIP_CONFIRM_ERR = 3,
    TIP_PWD_CONFIRM = 4,
    TIP_VARIFY_ERR = 5,
    TIP_USER_ERR = 6
};

enum ClickLbState{
    Normal = 0,
    Selected = 1
};

enum ReqId{
    ID_GET_VERIFY_CODE = 1001,  //获取验证码
    ID_REG_USER = 1002 ,        //注册用户
    ID_RESET_PWD = 1003,        //重置密码
    ID_LOGIN_USER = 1004,       //用户登录
    ID_CHAT_LOGIN = 1005,       //登陆聊天服务器
    ID_CHAT_LOGIN_RSP= 1006,    //登陆聊天服务器回包
    ID_SEARCH_USER_REQ = 1007, //用户搜索请求
    ID_SEARCH_USER_RSP = 1008, //搜索用户回包
    ID_ADD_FRIEND_REQ = 1009,  //添加好友申请
    ID_ADD_FRIEND_RSP = 1010,  //添加好友申请的回复
    ID_NOTIFY_ADD_FRIEND_REQ = 1011,
    // 注意 1009,1010,1011号信息 eg: ClienA发送给ChatServer1 1009, ChatServer1处理后返回 1010给ClientA, 同时ChatServer1通过grpc拿到ChatServer2，发送给ClientB
    ID_AUTH_FRIEND_REQ = 1013,  //认证好友请求
    ID_AUTH_FRIEND_RSP = 1014,  //认证好友回复
    ID_NOTIFY_AUTH_FRIEND_REQ = 1015,   //通知认证好友申请
    ID_TEXT_CHAT_MSG_REQ  = 1017,  //文本聊天信息请求
    ID_TEXT_CHAT_MSG_RSP  = 1018,  //文本聊天信息回复
    ID_NOTIFY_TEXT_CHAT_MSG_REQ = 1019, //通知用户文本聊天信息
    ID_CONFIRM_TEXT_CHAT_MSG_REQ = 1020,
    ID_CONFIRM_TEXT_CHAT_MSG_RSP = 1021,

    ID_GET_APPLY_LIST_REQ = 1040,	//用户刚登陆时只返回给他10条 别人想要添加他为好友的申请（因为一条信息是有限大小的，先第一条回复里
    //包含10个apply, 后续用户如果在他的客户端里向下翻动它的申请列表，则需要发送此请求来获取后续apply)
    ID_GET_APPLY_LIST_RSP = 1041,
    ID_GET_FRIEND_LIST_REQ = 1042,	//同ID_GET_APPLY_LIST_REQ
    ID_GET_FRIEND_LIST_RSP = 1043,
    ID_GET_OFFLINE_MESSAGE_REQ = 1044,	//client从database拉取离线消息
    ID_GET_OFFLINE_MESSAGE_RSP = 1045,
    ID_CONFIRM_OFFLINE_MSG_REQ = 1046,	//离线消息已收妥
    ID_CONFIRM_OFFLINE_MSG_RSP = 1047,
};

enum Modules{
    REGISTERMOD = 0, //注册模块
    RESETMOD = 1,
    LOGINMOD = 2,
};

enum ErrorCodes{
    SUCCESS = 0,
    ERR_JSON = 1, //json 解析失败
    ERR_NETWORK = 2, //网络错误
};

struct ServerInfo{
    QString Host;
    QString Port;
    QString Token; //身份验证令牌（通常用于连接后的鉴权）
    int Uid;  //用户的唯一标识符(UserID)
};

//聊天界面几种模式
enum ChatUIMode{
    SearchMode, //搜索模式
    ChatMode, //聊天模式
    ContactMode, //联系模式
    SettingsMode, //设置模式
};

//自定义QListWidgetItem的几种类型
enum ListItemType{
    CHAT_USER_ITEM, //聊天用户
    CONTACT_USER_ITEM, //联系人用户
    SEARCH_USER_ITEM, //搜索到的用户
    ADD_USER_TIP_ITEM, //提示添加用户
    INVALID_ITEM,  //不可点击条目
    GROUP_TIP_ITEM, //分组提示条目
    LINE_ITEM,  //分割线
    APPLY_FRIEND_ITEM, //好友申请
};

enum class ChatRole{
    Self,
    Other
};

struct MsgInfo{
    QString msgFlag;//"text,image,file"
    QString content;//表示文件和图像的url,文本信息
    QPixmap pixmap;//文件和图片的缩略图
};


//消息发送/阅读状态（延迟显示在气泡旁边的小图标）
enum class MsgStatus{
    SENDING = 0,      // 已发出，等服务器回执
    FAILED  = 1,      // 发送失败（超时 / 服务器返回 error）
    DELIVERED = 2,    // 服务器已接收（online=true 表示已转发给在线对端）
    READ = 3,         // 对端已读，此功能暂时搁置？？？？？？？？
    RECEIVED = 4,     /*对于对端收到了我给她发的消息，她应该设置收到的消息的状态为什么呢？ 其实应该不设置的 ———— 1.MsgStatus用来描述发送的进度的状态
                        2.void ChatPage::AppendChatMsg(std::shared_ptr<ChatDataBase> msg){
                                    ...
                                    ...
                                if(msg_role == ChatRole::Self){
                                    chat_item_base->setStatus(msg->GetStatus());
                                }
                                    ...
                                    ...
                        这里不会设置别人给我发送信息的状态，只会设置我发送信息给别人的状态，因此不设置最好
                    but ChatDataBase 数据结构里must有status，因此设置RECEIVED进行占位，保证不报错
                   */
};

enum class ChatMsgType{
    TEXT = 0,
    PIC = 1,
    FILE = 2
};

// enum class AppendMsgCode{
//     ADD_TO_LOCAL_AND_RUNING = 0, //添加到本地缓存和运行缓存里
//     ADD_TO_RUNING_ONLY = 1,           //仅仅添加到运行缓存里
//     CANT_ADD = 2,               //本地缓存和运行缓存里已经有了，无法再次添加
// };
enum class AppendMsgCode{
    ADDED = 0,                        // 新增 + 已在库        → ACK ✅ 显示 ✅
    ADDED_MEMORY_ONLY = 1,            // 新增 + 只在内存      → 不 ACK   显示 ✅
    ALREADY_EXISTS = 2,               // 已存在 + 已在库和内存 → ACK ✅
    ALREADY_EXISTS_MEMORY_ONLY = 3,   // 已存在 + 只在内存    → 不 ACK
    PERSIST_FAILED = 4,               // 写失败，没入内存     → 不 ACK   不显示
};

/*
 * 1.维度           enum MsgStatus（无 class）                         enum class ChatMsgType（有 class）
名字作用域	枚举值直接进入外层作用域，UN_READ、READED 全局可见        只能通过 ChatMsgType::TEXT 访问，裸写 TEXT 编译不过
隐式转 int	✅ 可以：int x = UN_READ;                            ❌ 不行：必须 static_cast<int>(ChatMsgType::TEXT)
与其它类型比较	容易误写：if(UN_READ == SomeOtherEnum::X) 有时能编过	 编不过，类型不匹配直接报错

    2.
        qDebug() << ChatMsgType::TEXT;                     // ❌ 没有匹配的 operator<<
        qDebug() << static_cast<int>(ChatMsgType::TEXT);   // ✅
    3.
        MsgStatus s = SENDING;                 // ✅ 能编（名字泄漏 + 隐式转换）
        int n = MsgStatus::SENDING;            // ✅ 能编（无 class 时 :: 也能用，只是多余）

        ChatMsgType t = ChatMsgType::TEXT;     // ✅
        ChatMsgType t2 = TEXT;                 // ❌ error: 'TEXT' was not declared
        int n2 = ChatMsgType::TEXT;            // ❌ error: cannot convert 'ChatMsgType' to 'int'
*/

enum class WallpaperLayoutMode{Fill = 0,
                  Fit,
                  Center,
                  Tile,
              };

// 图片缩放后占多大
//src: 图片尺寸 target:窗口/视图尺寸 返回适配model的图片尺寸
inline QSize wallpaperFinalSize(WallpaperLayoutMode mode, const QSize& src, const QSize& target){
    switch (mode) {
    case WallpaperLayoutMode::Fill:   return src.scaled(target, Qt::KeepAspectRatioByExpanding);
    case WallpaperLayoutMode::Fit:    return src.scaled(target, Qt::KeepAspectRatio);
    case WallpaperLayoutMode::Center: return src;   //返回原图
    case WallpaperLayoutMode::Tile:   return src;
    }
    return src;
}

// 图片左上角放在画布的哪里
inline QPoint wallpaperPlacement(WallpaperLayoutMode mode, const QSize& bitmap, const QSize& target){
    if (mode == WallpaperLayoutMode::Tile)
        return QPoint(0, 0);                       // 平铺从左上角开始
    return QPoint((target.width()  - bitmap.width())  / 2,
                  (target.height() - bitmap.height()) / 2);   // 其余居中（可能为负）
}

inline QRect wallpaperPixelRect(const QRect& logical, qreal dpr){
    const int left   = qRound(logical.x() * dpr);
    const int top    = qRound(logical.y() * dpr);
    const int right  = qRound((logical.x() + logical.width())  * dpr);
    const int bottom = qRound((logical.y() + logical.height()) * dpr);
    return QRect(left, top, right - left, bottom - top);
}

/* QColor → 十六进制字符串。
   withAlpha = false：返回 "#rrggbb"（QSS 最安全的写法）
   withAlpha = true ：返回 "#aarrggbb"，与 QColor::name(QColor::HexArgb) 一致
   upperCase：是否转大写，默认小写（和工程里现有色值存储一致）
   无效颜色返回空 QString —— 调用方自己决定回退（不要返回 "#000000"，那会被当成有效黑）。 */
inline QString colorToHex(const QColor& color, bool withAlpha = false, bool upperCase = false){
    if(!color.isValid())
        return QString();

    QString hex = color.name(withAlpha ? QColor::HexArgb : QColor::HexRgb);
    if(upperCase)
        hex = hex.toUpper();
    return hex;
}

/* HSLA：HSL 三通道 + 原样保留的 alpha。
   h ∈ [0, 360)，s/l/a ∈ [0, 1]。 */
struct HslColor{
    qreal h = 0.0;   // 色相（度）
    qreal s = 0.0;   // 饱和度
    qreal l = 0.0;   // 亮度
    qreal a = 1.0;   // 透明度，来自原 QColor，不参与色相计算
};

/* QColor → HSLA。
   灰度/黑白：Qt 的 getHslF 会把色相置为 -1，这里统一归一成 0。
   无效颜色：返回全 0（h=s=l=0, a=1），调用方可用 isValid 之外的逻辑自行判断。 */
inline HslColor colorToHsl(const QColor& color){
    HslColor out;
    if(!color.isValid())
        return out;

    float h = 0.0, s = 0.0, l = 0.0, a = 1.0;
    color.getHslF(&h, &s, &l, &a);   // Qt6：h/s/l/a 都是 [0,1]，灰度时 h = -1

    if(h < 0.0)
        h = 0.0;                     // 灰度：色相无定义，归一为 0

    out.h = h * 360.0;               // 转成“度”，更好读、也方便和设计稿对齐
    out.s = s;
    out.l = l;
    out.a = a;
    return out;
}

/* 反向：HSLA → QColor（可选，方便来回调）。
   colorToHsl 的输出直接能喂进来，h 用度。 */
inline QColor hslToColor(const HslColor& hsl){
    return QColor::fromHslF(hsl.h / 360.0,
                            qBound(0.0, hsl.s, 1.0),
                            qBound(0.0, hsl.l, 1.0),
                            qBound(0.0, hsl.a, 1.0));
}

enum class ThemeChange{
    WallpaperImage,   // 路径 / 布局模式 / tokens().bg 变了
    WallpaperOpacity, // 只影响 painter.setOpacity
    WallpaperBlur,
    SurfaceTintOpacity,      // 只影响遮罩
    SurfaceWpOpacity,
    SurfaceBlur,
    SurfaceColor,
    SurfacePanelOpacity,
    Other
};

inline void applyToneProperty(QWidget* root, int tone){
    if(!root)
        return;

    const QVariant v = (tone < 0)? QVariant()  :  QVariant(tone < 140 ? QStringLiteral("dark"): QStringLiteral("light"));

    if(root->property("tone") == v)
        return;

    root->setProperty("tone", v);
    repolish(root);
    // 让后代重新匹配 [tone=...] 后代选择器
    const auto children = root->findChildren<QWidget*>();
    for(QWidget* w : children)
        repolish(w);
}

enum mine_slider_default{
    alpha_min_ = 0,
    alpha_max_ = 100,
    blur_min_ = 0,
    blur_max_ = 40,
    panel_min = 0,
    panel_max = 100,
};

//申请好友标签输入框最低长度 mix_apply_label_ed_len
const int MIN_APPLY_LABEL_ED_LEN = 40;

const QString add_prefix = "添加标签 ";
//------------对于lb_list而言-----------
//文本离容器右边至少留 5px 的呼吸空间，不至于紧贴着边
const std::size_t tip_offset = 5;
//两标签之间的距离
const std::size_t tip_gap = 15;
//-----------对于grid_wid而言-----------
const std::size_t friend_lb_gap = 2;
const std::size_t friend_lb_vertical_gap = 6;

// 用于测试---------------------------
inline std::vector<QString>  strs ={"hello world !",
                             "nice to meet u",
                             "New year，new life",
                             "You have to love yourself",
                             "My love is written in the wind ever since the whole world is you"};

inline std::vector<QString> heads = {
    ":/res/head_1.jpg",
    ":/res/head_2.jpg",
    ":/res/head_3.jpg",
    ":/res/head_4.jpg",
    ":/res/head_5.jpg"
};

inline std::vector<QString> names = {
    "llfc",
    "zack",
    "golang",
    "cpp",
    "java",
    "nodejs",
    "python",
    "rust",
    "veu",
    "qt",
    "cc",
    "json",
    "protobuf",
    "linux",
    "epoll",
    "javaScript",
    "lua",
    "react"
};
#endif // GLOBAL_H
