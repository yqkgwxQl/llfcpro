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
#include <QScreen>
#include <QFileSystemWatcher>
#include <QDateTime>
#include <optional>
#include <QImage>

struct WallpaperSnapshot{
    QImage pixels;          // 这里并非原始图片的QImage，而是经过对比原始图片和屏幕各自的尺寸后scaled的pixels
    QSize layoutSize;       // 原图逻辑尺寸，Center / Tile 不使用降采样尺寸(why? why不适用pixels.size()在适应对应的model拿到final_size?
                //用按屏幕缩放后的 pixels.size() 做 Center/Tile”，本质上等于把 Center 改成 Fit、把 Tile 改成‘按屏幕铺’
                //center和tile则是使用原生图，该怎么center，怎么tile都是按照原图进行center和tile，而非
    //eg: tile变为屏幕尺寸后，缩放到屏幕里，然后看起来就是仅仅一张原图，而非正常tile的多张原图tile
    //eg: center变为屏幕尺寸后，缩放到屏幕里，然后看起来就仅仅是一个位于中心的可能缩小后的原图，而非只能看见原图占屏幕的中心一小部分的内容
    quint64 sourceRevision = 0; //用来处理“同一路径换了图”的情况
    quint64 rasterRevision = 0; // why不直接使用pixels位图来直接进行判断是否是此位图呢？
        //因为绘制能用位图，但缓存判断需要一个便宜的“身份标量”；位图本身不能每帧比，失败时还没有位图。 ————> 用来标识位图唯一性
    QString error; //	失败原因（reader.errorString()），成功时为空
};

// 主题管理器：负责"令牌 → QSS 字符串 → 应用到整个应用"
struct SurfaceSpec{
    QString     key;        // "list" / "chat" / "input" ... ————> 配置的每一组的名字
    QStringList selectors;  // 对应的 QSS 选择器
    QString     colorToken; // "surface" / "bg" / "sideBar" ————> 底色从哪个令牌取
    qreal       wpOpacity;      // 区域壁纸透明度系数 ————> 实际壁纸不透明度 = wallpaperOpacity(0~100%) × wpOpacity
    qreal       tintOpacity;      //colorToken对应的颜色遮罩的Opacity
    int         blur;           // -1 = 未设置（跟随全局），0 = 不额外模糊，>0 = 额外模糊
    qreal       panelOpacity;         // 小区域整体叠加透明度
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
    void reloadWallpaper();
    void setWallpaperPath(const QString& path);
    void setWallpaperBlur(int blur);
    void setWallpaperMode(WallpaperLayoutMode mode);
    void setWallpaperOpacity(double opacity);
    // void setWallpaperScrimAlpha(int alpha);

    //如果有壁纸的话，让一些组件变透明，防止壁纸看不见
    QString wallpaperOverride()const;
    qreal  surfaceWpOpacity(const QString& key)const;
    void setSurfaceWpOpacity(const QString& key, qreal opacity);
    qreal  surfaceTintOpacity(const QString& key)const;
    void setSurfaceTintOpacity(const QString& key, qreal opacity);
    qreal realRegionWpOpacity(const QString& key)const;
    int surfaceBlur(const QString& key) const;
    void setSurfaceBlur(const QString& key, int blur);
    int realRegionWpBlur(const QString &key)const;
    QColor surfaceColor(const QString& key)const;
    void setSurfaceColor(const QString& key, const QColor& color);
    qreal surfacePanelOpacity(const QString& key)const;
    void  setSurfacePanelOpacity(const QString& key, qreal opacity);

    WallpaperSnapshot wallpaperImage();
    QImage wallpaperCanvas(const QSize& anchorSize, qreal dpr);
    int toneForRect(const QRect& windowRect, const QSize& anchorSize, qreal dpr, const QString& surfaceKey);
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
    double _wallpaperOpacity = 1.0;  //全局壁纸强度
    int _wallpaperScrimAlpha = 0;

    QHash<QString, qreal> _surfaceWpOpacitys;
    QHash<QString, qreal> _surfaceTintOpacitys;
    QHash<QString, int> _surfaceBlurs;
    QHash<QString, QColor> _surfaceColors;
    QHash<QString, qreal> _surfacePanelOpacitys;
    QString resolveSurfaceColor(const QString& token)const;

    struct WallpaperFileStamp{
        bool exists = false; //路径当前是否存在且是普通文件
        qint64 size = 0;     //字节数
        QDateTime modified;  //最后修改时间
        bool operator==(const WallpaperFileStamp& other) const;
    };
    /*1.为什么不能只用 modified+++++++++++++++++++++++++++++++++
            FAT/exFAT 的时间粒度是 2 秒，网络盘可能更粗；
            有些编辑器/同步工具会保留原 mtime；
        所以加 size 做第二信号。

        2.为什么必须单独有 exists?+++++++++++++++++++++++++++++++++
            文件不存在时，QFileInfo::size() 返回 0、lastModified() 无效；没有 exists，你无法区分“文件缺失”和“0 字节文件”，删除也检测不到。

        3.一张表看清“谁能抓到”+++++++++++++++++++++++++++++++++
        场景                                  modified     size     只看 mtime       mtime + size
        exFAT / 网络盘，2 秒内保存两次            相同	     通常不同	    ❌ 漏	       ✅ 抓到
        解压 / 同步覆盖，保留原时间               相同	     通常不同	    ❌ 漏	       ✅ 抓到
        同大小、重新编码                         变了	     可能相同  	✅ 抓到	       ✅ 抓到
        同大小 + 同时间戳的替换                   相同	     相同	    ❌ 漏	       ❌ 漏

        4.兜底+++++++++++++++++++++++++++++++++
        最后一行就是两个字段都救不了的情况——所以代码里还有两层兜底：
            QFileSystemWatcher 的文件通知：收到通知时强制推进版本（_wallpaperFileChanged），根本不看 stamp；
            reloadWallpaper()：用户重选同一路径时强制刷新。
        stamp 只是“没有通知可用时”（应用重新激活、网络盘丢通知）的廉价兜底，不是唯一依据。*/
    struct WallpaperCanvasKey {
        quint64 sourceRevision;
        quint64 rasterRevision;
        QSize anchorSize;
        qreal dpr;
        WallpaperLayoutMode mode;
        QColor base;
        bool operator==(const WallpaperCanvasKey& other) const;
    };
    //std::optional 需要表达“可能没有值”并且不想用指针/bool+值 时用它；判
    QFileSystemWatcher _wallpaperWatcher; //盯当前壁纸文件+它所在目录
    QTimer _wallpaperWatchDebounce;       //100 ms单次定时器，把“一次保存动作“产生的多条通知合并成一次刷新
    bool _wallpaperFileChanged = false;   //标记“这次是文件本身的变更通知“(不是目录变化) 下次刷新强制推进版本
    WallpaperFileStamp _wallpaperStamp;   //上一次核对时的文件元数据(exists/size/mtime)，用于和新的比较

    quint64 _sourceRevision = 0;
    quint64 _rasterRevision = 0;

    std::optional<WallpaperSnapshot> _sourceSnapshot;
    QImage _canvas;
    std::optional<WallpaperCanvasKey> _canvasKey;

    WallpaperFileStamp readWallpaperFileStamp()const;
    void updateWallpaperWatches();
    void invalidateWallpaperSource();
    void setWallpaperSource(const QString& path);
    void refreshWallpaperFile(bool force);
};

#endif // LLFC_THEME_MANAGER_H