#ifndef PILLCOMBO_H
#define PILLCOMBO_H

#include <QWidget>
#include <QStringList>

class PillComboPopup;

// 胶囊选择器：左边文字 + 右边绿色圆角块（上下双箭头）。
// 未点击时是一颗“胶囊”；点击后在下方弹出白色圆角卡片，当前项绿色高亮。
// 颜色全部取自 ThemeManager 令牌，不依赖 QSS。
class PillCombo : public QWidget
{
    Q_OBJECT
public:
    explicit PillCombo(QWidget* parent = nullptr);
    ~PillCombo() override = default;

    QString     text() const;                   // 当前选中项的显示文字
    QStringList options() const { return _options; }
    int         currentIndex() const { return _current; }

    void setOptions(const QStringList& options, int current = 0);  // 设置候选项
    void setCurrentIndex(int index);                                // 代码里切选中项

    QSize sizeHint() const override;            // 按文字宽度算胶囊宽度
    QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void currentIndexChanged(int index);        // 选中项变化（代码/弹层都会触发）
    void activated(int index);                  // 用户在弹层里点击并确认

protected:
    void paintEvent(QPaintEvent* event) override;      // 画胶囊 + 绿块 + 双箭头 + 文字
    void mousePressEvent(QMouseEvent* event) override; // 左键：打开弹层
    void keyPressEvent(QKeyEvent* event) override;     // 空格/回车打开，方向键切换

private:
    void openPopup();                            // 计算位置并显示弹层
    void applySelection(int index, bool emitActivated); // 应用选中项并决定是否发信号

    QStringList     _options;                    // 候选项
    int             _current = 0;                // 当前下标
    PillComboPopup* _popup   = nullptr;          // 弹层（懒创建，复用）
};

#endif // PILLCOMBO_H