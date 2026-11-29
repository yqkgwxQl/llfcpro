#include "pillcombo.h"
#include "../theme/ThemeManager.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QScreen>
#include <QGuiApplication>

#include <functional>

// 关闭态的尺寸与内边距（改这里就能整体缩放）
namespace {
constexpr int kHeight     = 32;   // 胶囊高度
constexpr int kPadLeft    = 12;   // 文字左边距
constexpr int kBlockGap   = 3;    // 绿块与胶囊边缘的间距
constexpr int kRadius     = 8;    // 绿块/菜单项圆角
constexpr int kItemH      = 36;   // 弹层里每项高度
constexpr int kItemGap    = 4;    // 菜单项之间的间距
constexpr int kCardPad    = 8;    // 卡片内边距
constexpr int kShadow     = 10;   // 阴影向外扩散的宽度
constexpr int kCardRadius = 12;   // 卡片圆角
}

// ---------------------------------------------------------------- 弹出层
// 只负责“画卡片 + 命中测试 + 回调”，没有信号，所以不需要 Q_OBJECT。
class PillComboPopup : public QWidget
{
public:
    explicit PillComboPopup(QWidget* parent)
        : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint) // 顶层弹出层，点外面自动关闭
    {
        setAttribute(Qt::WA_TranslucentBackground);            // 支持阴影透明边
        setMouseTracking(true);                                // 需要 hover 高亮
    }

    // 每次弹出前刷新数据并重新计算大小
    void setOptions(const QStringList& options, int current)
    {
        _options = options;
        _current = current;
        _hover   = -1;
        resize(sizeHint());
    }

    void setPickCallback(std::function<void(int)> cb) { _onPick = std::move(cb); }

    // 宽度取“最长文字 + 内边距 + 阴影”，高度按项数累加
    QSize sizeHint() const override
    {
        QFontMetrics fm(font());
        int textW = 0;
        for (const QString& s : _options)
            textW = qMax(textW, fm.horizontalAdvance(s));

        const int w = qMax(160, textW + 2 * kCardPad + 24 + 2 * kShadow);
        const int h = 2 * (kCardPad + kShadow)
                      + _options.size() * kItemH
                      + qMax(0, _options.size() - 1) * kItemGap;
        return QSize(w, h);
    }

protected:
    // 画三层：阴影 → 白卡片 → 选项（选中绿底白字，悬停灰底）
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const auto& t = ThemeManager::GetInstance()->tokens();
        const QRect card = rect().adjusted(kShadow, kShadow, -kShadow, -kShadow);

        // 1. 阴影：多层低透明度圆角矩形叠加，避免额外窗口特效
        p.setPen(Qt::NoPen);
        for (int i = 0; i < kShadow; ++i) {
            p.setBrush(QColor(0, 0, 0, 3));
            p.drawRoundedRect(card.adjusted(-i, -i, i, i),
                              kCardRadius + i, kCardRadius + i);
        }

        // 2. 白色卡片 + 1px 边框
        p.setPen(QPen(QColor(t.border), 1));
        p.setBrush(QColor(t.surface));
        p.drawRoundedRect(card, kCardRadius, kCardRadius);

        // 3. 逐项绘制
        QRect item(card.left() + kCardPad,
                   card.top() + kCardPad,
                   card.width() - 2 * kCardPad,
                   kItemH);

        for (int i = 0; i < _options.size(); ++i) {
            const bool selected = (i == _current);
            const bool hovered  = (i == _hover);

            if (selected || hovered) {
                p.setPen(Qt::NoPen);
                p.setBrush(selected ? QColor(t.accentFill) : QColor(t.hover));
                p.drawRoundedRect(item, kRadius, kRadius);
            }

            p.setPen(selected ? QColor(t.onAccent) : QColor(t.text));
            p.drawText(item.adjusted(12, 0, -12, 0),
                       Qt::AlignVCenter | Qt::AlignLeft,
                       _options.at(i));

            item.translate(0, kItemH + kItemGap);
        }
    }

    // 点击某项：先关弹层再回调，避免回调里刷新界面时弹层还压着
    void mousePressEvent(QMouseEvent* e) override
    {
        const int idx = indexAt(e->pos());
        if (idx >= 0 && _onPick) {
            auto cb = _onPick;
            close();
            cb(idx);
            return;
        }
        close();
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        const int idx = indexAt(e->pos());
        if (idx != _hover) { _hover = idx; update(); }
    }

    void leaveEvent(QEvent*) override { _hover = -1; update(); }

private:
    // 坐标 → 项下标；越界返回 -1
    int indexAt(const QPoint& pos) const
    {
        const QRect card = rect().adjusted(kShadow, kShadow, -kShadow, -kShadow);
        int y = card.top() + kCardPad;
        for (int i = 0; i < _options.size(); ++i) {
            const QRect r(card.left() + kCardPad, y,
                          card.width() - 2 * kCardPad, kItemH);
            if (r.contains(pos)) return i;
            y += kItemH + kItemGap;
        }
        return -1;
    }

    QStringList              _options;
    int                      _current = 0;
    int                      _hover   = -1;
    std::function<void(int)> _onPick;   // 选中回调（由 PillCombo 注入）
};

// ---------------------------------------------------------------- PillCombo
PillCombo::PillCombo(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);                      // 可 Tab 聚焦
    setCursor(Qt::PointingHandCursor);                    // 手型光标
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed); // 不被布局拉伸

    // 主题变化（换色/换壁纸）时重绘，颜色始终跟随令牌
    connect(ThemeManager::GetInstance().get(), &ThemeManager::sigChanged,
            this, [this]{ update(); });
}

QString PillCombo::text() const { return _options.value(_current); }

// 设置候选项；current 越界会被夹到合法范围
void PillCombo::setOptions(const QStringList& options, int current)
{
    _options = options;
    _current = qBound(0, current, qMax(0, _options.size() - 1));
    updateGeometry();   // 文字变了，sizeHint 也变
    update();
}

// 代码里切换选中项（不发 activated，只发 currentIndexChanged）
void PillCombo::setCurrentIndex(int index)
{
    if (_options.isEmpty()) return;
    const int i = qBound(0, index, _options.size() - 1);
    if (i == _current) return;
    _current = i;
    update();
    emit currentIndexChanged(i);
}

// 宽度 = 最长文字 + 左边距 + 绿块 + 右侧留白
QSize PillCombo::sizeHint() const
{
    QFontMetrics fm(font());
    int textW = 0;
    for (const QString& s : _options)
        textW = qMax(textW, fm.horizontalAdvance(s));

    const int blockW = kHeight - 2 * kBlockGap;
    return QSize(textW + kPadLeft + blockW + 2 * kBlockGap + 12, kHeight);
}

// 关闭态：胶囊 + 绿块 + 上/下双箭头 + 文字
void PillCombo::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const auto& t = ThemeManager::GetInstance()->tokens();
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5); // 0.5 让描边不糊
    const qreal  rad = r.height() / 2.0;

    // 1. 胶囊底
    p.setPen(QPen(QColor(t.border), 1));
    p.setBrush(QColor(t.surface));
    p.drawRoundedRect(r, rad, rad);

    // 2. 右侧绿色圆角块
    const qreal block = r.height() - 2 * kBlockGap;
    const QRectF blockRect(r.right() - block - kBlockGap,
                           r.top() + kBlockGap, block, block);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(t.accentFill));
    p.drawRoundedRect(blockRect, kRadius, kRadius);

    // 3. 上下双箭头（两条折线，圆头笔帽）
    p.setPen(QPen(QColor(t.onAccent), 1.6, Qt::SolidLine,
                  Qt::RoundCap, Qt::RoundJoin));
    const QPointF c = blockRect.center();
    const qreal dx = 4.0, dy = 3.0;

    QPainterPath up;
    up.moveTo(c.x() - dx, c.y() - 2);
    up.lineTo(c.x(),      c.y() - 2 - dy);
    up.lineTo(c.x() + dx, c.y() - 2);

    QPainterPath down;
    down.moveTo(c.x() - dx, c.y() + 2);
    down.lineTo(c.x(),      c.y() + 2 + dy);
    down.lineTo(c.x() + dx, c.y() + 2);

    p.drawPath(up);
    p.drawPath(down);

    // 4. 文字（垂直居中，左对齐）
    p.setPen(QColor(t.text));
    const QRectF textRect(r.left() + kPadLeft, r.top(),
                          blockRect.left() - r.left() - kPadLeft - 6,
                          r.height());
    p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text());
}

// 左键点击整个胶囊都打开弹层
void PillCombo::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton) {
        openPopup();
        return;
    }
    QWidget::mousePressEvent(e);
}

// 键盘：空格/回车打开；方向键直接切换（会发 currentIndexChanged）
void PillCombo::keyPressEvent(QKeyEvent* e)
{
    switch (e->key()) {
    case Qt::Key_Space:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        openPopup();
        return;
    case Qt::Key_Up:
    case Qt::Key_Left:
        setCurrentIndex(_current - 1);
        return;
    case Qt::Key_Down:
    case Qt::Key_Right:
        setCurrentIndex(_current + 1);
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(e);
}

// 计算弹层位置：默认在下方 4px；超出屏幕则翻到上方 / 左右贴边
void PillCombo::openPopup()
{
    if (_options.isEmpty()) return;

    if (!_popup) {
        _popup = new PillComboPopup(this);
        _popup->setPickCallback([this](int idx){ applySelection(idx, true); });
    }
    _popup->setOptions(_options, _current);

    const QSize s = _popup->sizeHint();
    QPoint pos = mapToGlobal(QPoint(0, height() + 4));

    QScreen* scr = QGuiApplication::screenAt(pos);
    if (!scr) scr = QGuiApplication::primaryScreen();
    const QRect avail = scr->availableGeometry();

    if (pos.y() + s.height() > avail.bottom())                  // 下面放不下 → 翻到上面
        pos.setY(mapToGlobal(QPoint(0, 0)).y() - s.height() - 4);
    if (pos.x() + s.width() > avail.right())                    // 右边越界 → 左移
        pos.setX(avail.right() - s.width());
    if (pos.x() < avail.left())                                 // 左边越界 → 贴左
        pos.setX(avail.left());

    _popup->move(pos);
    _popup->resize(s);
    _popup->show();
}

// 应用选中项：changed 时发 currentIndexChanged；用户确认时再发 activated
void PillCombo::applySelection(int index, bool emitActivated)
{
    if (index < 0 || index >= _options.size()) return;
    const bool changed = (index != _current);
    _current = index;
    update();
    if (changed)       emit currentIndexChanged(index);
    if (emitActivated) emit activated(index);
}