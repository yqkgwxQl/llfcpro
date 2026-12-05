#ifndef LLFC_THEME_MANAGER_H
#define LLFC_THEME_MANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QHash>
#include <QColor>
#include "singleton.h"
#include "ThemeTokens.h"
#include <QTimer>

class QScreen;

// 主题管理器：负责"令牌 → QSS 字符串 → 应用到整个应用"

struct SurfaceSpec{
    QString     key;        // "list" / "chat" / "input" ... ————> 配置的每一组的名字
    QStringList selectors;  // 对应的 QSS 选择器
    QString     colorToken; // "surface" / "bg" / "sideBar" ————> 底色从哪个令牌取
    qreal       wpOpacity;      // 区域壁纸透明度系数 ————> 实际壁纸不透明度 = wallpaperOpacity(0~100%) × wpOpacity
    qreal       tintOpacity;      //colorToken对应的颜色遮罩的Opacity
    int         blur;           // -1 = 未设置（跟随全局），0 = 不额外模糊，>0 = 额外模糊
};

class ThemeManager : public QObject, public Singleton<ThemeManager>{
    Q_OBJECT
    friend class Singleton<ThemeManager>;
public:
    ~ThemeManager();

    QTimer _saveTimer;      //防止频繁save(), 频繁写盘
    void load();        // theme.ini → _tokens（读不到就用默认值）
    void save() const;  // _tokens → theme.ini


    QString buildQss(); // 模板 + 令牌替换（public 方便调试/测试）
    void apply();       // 脏了才重建 QSS，然后 qApp->setStyleSheet()


    const ThemeTokens& tokens()const;
    void setTokens(const ThemeTokens& t);   // 置脏，不立即应用
    void setAccent(const QColor& base);     // = setTokens(tokensForAccent(base))
    void resetToDefault();

    bool hasWallpaper()const;
    QString wallpaperPath()const;
    int wallpaperBlur()const;
    WallpaperLayoutMode wallpaperMode()const;
    qreal wallpaperOpacity()const;
    // int wallpaperScrimAlpha()const;
    void setWallpaperPath(const QString& path);
    void setWallpaperBlur(int blur);
    void setWallpaperMode(WallpaperLayoutMode mode);
    void setWallpaperOpacity(double opacity);
    // void setWallpaperScrimAlpha(int alpha);

    //如果有壁纸的话，让一些组件变透明，防止壁纸看不见
    QString wallpaperOverride()const;
    qreal  surfaceWpOpacity(const QString& key) const;
    void setSurfaceWpOpacity(const QString& key, qreal opacity);
    qreal  surfaceTintOpacity(const QString& key) const;
    void setSurfaceTintOpacity(const QString& key, qreal opacity);
    qreal realRegionWpOpacity(const QString& key)const;
    int surfaceBlur(const QString& key) const;
    void setSurfaceBlur(const QString& key, int blur);
    int realRegionWpBlur(const QString &key)const;
    QColor surfaceColor(const QString& key) const;
    void setSurfaceColor(const QString& key, const QColor& color);
    QStringList surfaceKeys() const;               // 给设置界面遍历用

    QImage wallpaperCanvas(const QSize& anchorSize, QScreen* screen);
    int toneForRect(const QRect& windowRect, const QSize& anchorSize, QScreen* screen, const QString& surfaceKey);
signals:
    void sigChanged(ThemeChange reason);  // 壁纸层 监听它重绘
public slots:
    void slot_flushPendingSave();
private:
    ThemeManager();

    ThemeTokens _tokens = defaultTokens();
    QString     _cachedQss;
    bool        _dirty = true;

    QString _wallpaperPath = "";
    int _wallpaperBlur = 0;
    WallpaperLayoutMode _wallpaperMode = WallpaperLayoutMode::Fill;
    double _wallpaperOpacity = 1.0;
    int _wallpaperScrimAlpha = 0;

    // int _toneTitle  = -1;    // 0..255，-1 表示无壁纸/算不出来  ————> 用来计算title_wid处是偏暗还是偏亮，如果偏暗：黑底白字；如果偏亮：白底黑字 保证能够看到对端用户的名字
    // int _toneBody = -1;
    // QImage getScaledImage(const QString& path, QSize size)const;
    // int computeWallpaperTone(const QImage& img, double fromRatio, double toRatio)const;
    // void updateTone();
    QHash<QString, qreal> _surfaceWpOpacitys;
    QHash<QString, qreal> _surfaceTintOpacitys;
    QHash<QString, int> _surfaceBlurs;
    QHash<QString, QColor> _surfaceColors;
    QString resolveSurfaceColor(const QString& token)const;

    QImage  _srcCache;          // 解码后的原图（已缩到屏幕内），只在换壁纸时重读
    QString _srcKey;            // 记录 _srcCache 对应哪个路径
    bool    _srcTried = false;  // 防止坏图路径每次绘制都重解码
    QImage  _canvas;            // 整窗画布缓存
    QString _canvasKey;         // 画布指纹
};

#endif // LLFC_THEME_MANAGER_H