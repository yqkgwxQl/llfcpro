#include "ThemeManager.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QImageReader>
#include <QPainter>
#include <QFileInfo>
#include <QtMath>

namespace {
    const char* kTemplatePath = ":/style/stylesheet.tokened.qss";
    const char* kIniGroup     = "theme";

// 壁纸模式下"每个区域"的底色 + 透明度。
// 选择器规则：必须和主表 stylesheet.tokened.qss 里的特异性持平或更高，
// 否则会被主表压住（QSS 按特异性比较，不是按书写顺序）。
const QVector<SurfaceSpec>& surfaceSpecs(){
    static const QVector<SurfaceSpec> kTable = {
        // key        选择器（必须带祖先 id）                                                    colorToken    wpOpacity  tintOpacity blur  panelOpacity
        {"main_side",{"#chat_user_wid", "#side_bar"},                                         "surface", 1.0,       0.0,        0,         1.0},
        {"main_page",{"#chat_page", "#friend_apply_page"},                                    "surfaceAlt", 1.0,       0.0,        0,      1.0},
        {"sideBar",{"#side_bar"},                                                             "sideBar",    1.0,       0.0,        0,      1.0},

        // 列表列：三个列表都是 chat_user_wid 的子控件，和主表逐字对齐
        {"list",    {"#chat_user_wid #chat_user_list",
                       "#chat_user_wid #search_list",
                       "#chat_user_wid #con_user_list"},                                         "bg",      1.0,       0.0,       0,      1.0},

        // 聊天页：只给页面根铺色（chat_bg 在主表里已是 transparent，会跟着根走）
        // {"chat",      {"#chat_page"},                                                            "surfaceAlt",    1.0,       0.0,      0},
        {"chat",    {"#chat_page", "#chat_data_wid #chat_data_list"},                                        "surfaceAlt",    1.0,       0.0,     0,      1.0},
        {"title",   {"#chat_data_wid  #title_wid", "#friend_apply_page #friend_apply_wid #friend_apply_lb"},  "surfaceAlt",    1.0,      0.0,     0,      0.85},
        {"toolbar", {"#tool_wid"},                                                            "surfaceAlt",   1.0,     0.784,      0,      0.85},
        {"send",    {"#send_wid"},                                                            "surfaceAlt",   1.0,     0.705,      0,      0.85},
        {"edit",    {"#chat_data_wid #chat_edit"},                                            "surface",      1.0,     0.784,      0,      0.85},

        {"apply",   {"#friend_apply_page", "#friend_apply_wid", "#friend_apply_page #apply_friend_list"}, "surfaceAlt", 1.0,    0.0,        0,      1.0},

        {"search",  {"#search_wid"},                                                           "bg",         1.0,     0.0,        0,      1.0},
        // 申请好友对话框是独立顶层窗口：半透明会透出桌面，这里保持不透明
        {"applyDlg",{"#ApplyFriend",
                     "#ApplyFriend #scrollArea",
                     "#ApplyFriend #scrollcontent"},                                           "surface",     1.0,    1.0,        0,      1.0},
        };
        return kTable;
    }

QColor blendColor(const QColor& base, const QColor& top, qreal a){
    a = qBound(0.0, a, 1.0);
    return QColor::fromRgbF(
        base.redF()   * (1.0 - a) + top.redF()   * a,
        base.greenF() * (1.0 - a) + top.greenF() * a,
        base.blueF()  * (1.0 - a) + top.blueF()  * a);
}

int luminance(const QColor& c){
    return qRound(0.299 * c.red() + 0.587 * c.green() + 0.114 * c.blue());
}

QColor averageColor(const QImage& src){
    if (src.isNull())
        return QColor();

    // 统一成 32 位、非预乘 → 后面强转永远安全
    const QImage img = (src.format() == QImage::Format_RGB32 || src.format() == QImage::Format_ARGB32)
                           ? src
                           : src.convertToFormat(QImage::Format_RGB32);

    qint64 r = 0, g = 0, b = 0, n = 0;
    for (int y = 0; y < img.height(); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            r += qRed(line[x]);
            g += qGreen(line[x]);
            b += qBlue(line[x]);
            ++n;
        }
    }
    return n ? QColor(int(r / n), int(g / n), int(b / n)) : QColor();
}
}
// ---------------------------------------------------------------- 持久化
ThemeManager::~ThemeManager(){
    // aboutToQuit 已经处理过；这里只处理非正常路径
    if (QCoreApplication::instance())
        slot_flushPendingSave();
}

void ThemeManager::load(){

        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        QDir().mkpath(dir);                       // 首次不存在，必须建

        QSettings s(dir + QStringLiteral("/theme.ini"), QSettings::IniFormat);
        s.beginGroup(QString::fromUtf8(kIniGroup));

        ThemeTokens t = defaultTokens();
        // 遍历令牌表，不再逐个字段手写：加令牌只改 ThemeTokens.h
        for (const TokenSlot& slot : tokenSlots()) {
            const QString key = QString::fromLatin1(slot.key);
            t.*(slot.member) = s.value(key, t.*(slot.member)).toString();   // 读不到的键保持默认
        }
        /*
        原先是这样写的：
            t.sideBar          = s.value("sideBar",          t.sideBar).toString();
            t.bg               = s.value("bg",               t.bg).toString();
                ...
                ...
                ...
        s.value("sideBar",t.sideBar)
            从配置里读取键 "sideBar"
                如果读到了，就用配置里的值
                    如果没读到，就用默认值 t.sideBar
        */

        _surfaceWpOpacitys.clear();
        _surfaceTintOpacitys.clear();
        _surfaceBlurs.clear();
        _surfacePanelOpacitys.clear();
        for (const SurfaceSpec& spec : surfaceSpecs()) {
            const qreal wpOpacity = s.value("wpOpacity_" + spec.key, spec.wpOpacity).toDouble();
            const qreal tintOpacity = s.value("tintOpacity_" + spec.key, spec.tintOpacity).toDouble();
            const int blur = s.value("blur_" + spec.key, spec.blur).toInt();
            const QString color = s.value("color_" + spec.key, resolveSurfaceColor(spec.colorToken)).toString();
            const qreal panelOpacity = s.value("panelOpacity_" + spec.key, spec.panelOpacity).toDouble();
            _surfaceWpOpacitys[spec.key] = qBound(0.0, wpOpacity, 1.0);
            _surfaceTintOpacitys[spec.key] = qBound(0.0, tintOpacity, 1.0);
            _surfaceBlurs[spec.key] = blur;
            _surfaceColors[spec.key] = color;
            _surfacePanelOpacitys[spec.key] = qBound(0.0, panelOpacity, 1.0);
        }
        const QString savedPath = s.value("wallpaperPath", _wallpaperPath).toString();
        setWallpaperSource(savedPath.isEmpty() || savedPath.startsWith(":/")
                               ? savedPath : QDir::cleanPath(QFileInfo(savedPath).absoluteFilePath()));
        _wallpaperBlur   = qBound(0, s.value("wallpaperBlur", _wallpaperBlur).toInt(), 40);
        _wallpaperMode   = WallpaperLayoutMode(qBound(0, s.value("wallpaperMode", int(_wallpaperMode)).toInt(), 3));
        _wallpaperOpacity = qBound(0.0, s.value("wallpaperOpacity", _wallpaperOpacity).toDouble(), 1.0);
        // _wallpaperScrimAlpha = qBound(0, s.value("wallpaperScrim", _wallpaperScrimAlpha).toInt(), 255);

        s.endGroup();

        setTokens(t);                             // _dirty = true
    }

    void ThemeManager::save() const{
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        QDir().mkpath(dir);

        QSettings s(dir + QStringLiteral("/theme.ini"), QSettings::IniFormat);  //这里并不会if文件不存在就立即生成
        s.beginGroup(QString::fromUtf8(kIniGroup));

        for (const TokenSlot& slot : tokenSlots())
            s.setValue(QString::fromLatin1(slot.key), _tokens.*(slot.member));

        for (const SurfaceSpec& spec : surfaceSpecs()){
            s.setValue(QStringLiteral("wpOpacity_") + spec.key, surfaceWpOpacity(spec.key));
            s.setValue(QStringLiteral("tintOpacity_") + spec.key, surfaceTintOpacity(spec.key));
            s.setValue(QStringLiteral("blur_") + spec.key, surfaceBlur(spec.key));
            s.setValue(QStringLiteral("color_") + spec.key, resolveSurfaceColor(spec.colorToken));
            s.setValue(QStringLiteral("panelOpacity_") + spec.key, surfacePanelOpacity(spec.key));
        }

        s.setValue("wallpaperPath",    _wallpaperPath);
        s.setValue("wallpaperBlur",    _wallpaperBlur);
        s.setValue("wallpaperMode",    static_cast<int>(_wallpaperMode));
        s.setValue("wallpaperOpacity", _wallpaperOpacity);
        // s.setValue("wallpaperScrim",   _wallpaperScrimAlpha);

        s.endGroup();
        s.sync();                   //马上写文件
    }

// ---------------------------------------------------------------- 持久化

// ---------------------------------------------------------------- QSS 生成
//先拿到qss模板，即带有部分@XXXX@的qss，然后将@XXXX@ 替换为 _tokens里的对应项内容
QString ThemeManager::buildQss(){
    QFile f(QString::fromUtf8(kTemplatePath));
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "[theme] 打不开模板:" << kTemplatePath;
        return QString();
    }
    // 模板里有中文注释，必须 fromUtf8（原来的 fromLatin1 只是因为 QSS 主体是 ASCII）
    QString qss = QString::fromUtf8(f.readAll());
    /*
        f.readAll() 的产物：
            返回的是 QByteArray。它本质上是一个纯粹的 8 位字节容器，完全不关心编码，里面装的只是 0x00-0xFF 的二进制数据10。
        QString 的内部机制：
            Qt 的 QString 内部统一使用 UTF-16（16位宽字符）来存储 Unicode 字符
        为什么需要转换：
            由于底层的内存表征完全不同，必须通过一个明确的“解码器”告诉 Qt：“请按照 UTF-8 的编码规则，把这些 8 位的字节流重新组装成 16 位的 UTF-16 字符串。”
                fromUtf8() 就是执行这个解码过程的显式指令。
        如果省略 fromUtf8()，直接写 QString qss = f.readAll();，编译器会触发隐式转换。
            在 Qt 的底层设计中，这种隐式转换默认会调用 fromLatin1()（单字节编码）1017。Latin-1 仅支持 ASCII 和西欧字符，
                一旦你的 QSS 文件中包含任何非 ASCII 字符（例如中文注释、特殊的 Unicode 符号），就会被错误解析，直接导致乱码或数据丢失
    */
    f.close();

    const auto pairs = tokenPairs(_tokens);
    for (const auto& p : pairs)
        qss.replace(p.first, p.second);

    // 兜底：模板里出现没定义的令牌时，这里能直接看到
        //复制一份 QSS 字符串，然后删除其中所有 /* ... */ 形式的注释，包括跨行注释。
    QString bare = qss;
    static const QRegularExpression commentRe(
        QStringLiteral("/\\*.*?\\*/"), QRegularExpression::DotMatchesEverythingOption);
    bare.remove(commentRe);

    static const QRegularExpression leftover(QStringLiteral("@[A-Za-z][A-Za-z0-9]*@"));
    auto it = leftover.globalMatch(bare);
    while (it.hasNext())
        qWarning() << "[theme] 未定义令牌:" << it.next().captured();

    if (hasWallpaper())
        qss += wallpaperOverride();

    return qss;
}

void ThemeManager::apply(){
    if(_dirty){
        _cachedQss = buildQss();
        _dirty = _cachedQss.isEmpty();   // 只有成功才清脏，失败下次还能重试
    }
    // 静态销毁期 qApp 可能已经没了
    if(qApp)
        qApp->setStyleSheet(_cachedQss);

    // 注意：这里绝对不能再 emit sigChanged()。
    // main.cpp 里把 sigChanged 连到了 apply()，如果 apply() 再发信号，
    // 就会形成 sigChanged → apply → sigChanged → ... 的无限递归，
    // 栈溢出前 ChatDialog 等后注册的槽根本收不到信号。
    // 修改主题/壁纸的 setter 已经各自 emit 过 sigChanged。
}

const ThemeTokens& ThemeManager::tokens()const{
    return _tokens;
}
// ---------------------------------------------------------------- QSS 生成
// ---------------------------------------------------------------- 改主题
void ThemeManager::setTokens(const ThemeTokens& t){
    _tokens = t;
    _dirty = true;
    emit sigChanged(ThemeChange::WallpaperImage);
}

//目前我认为它主要是提高亮度？？？？？
void ThemeManager::setAccent(const QColor& base){
    setTokens(tokensForAccent(base));
}

void ThemeManager::resetToDefault(){
    setTokens(defaultTokens());
}
// ---------------------------------------------------------------- 改主题
bool ThemeManager::hasWallpaper()const{
    return !_wallpaperPath.isEmpty();
}

QString ThemeManager::wallpaperPath()const{
    return _wallpaperPath;
}

int ThemeManager::wallpaperBlur()const{
    return _wallpaperBlur;
}

WallpaperLayoutMode ThemeManager::wallpaperMode()const{
    return _wallpaperMode;
}

qreal ThemeManager::wallpaperOpacity()const{
    return _wallpaperOpacity;
}

// int ThemeManager::wallpaperScrimAlpha()const{
//     return _wallpaperScrimAlpha;
// }

void ThemeManager::reloadWallpaper(){
    _wallpaperWatchDebounce.stop();                  // 别让旧通知覆盖这次
    _wallpaperFileChanged = false;
    refreshWallpaperFile(true);                      // 强制推进
}

void ThemeManager::setWallpaperPath(const QString& path){
    const QString normalized = path.isEmpty() || path.startsWith(":/")
                                   ? path : QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    if(_wallpaperPath == normalized){               // ★ 同路径不再直接 return
        reloadWallpaper();
        return;
    }
    setWallpaperSource(normalized);
    _dirty = true; _saveTimer.start();               // 用户改配置 → 存盘
    emit sigChanged(ThemeChange::WallpaperImage);
}
void ThemeManager::setWallpaperBlur(int blur){
    int newBlur = qBound(0, blur, 40);
    if(_wallpaperBlur == newBlur)
        return;
    _wallpaperBlur = newBlur;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::WallpaperBlur);
}
void ThemeManager::setWallpaperMode(WallpaperLayoutMode mode){
    if(_wallpaperMode == mode)
        return;
    _wallpaperMode = mode;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::WallpaperImage);
}
void ThemeManager::setWallpaperOpacity(double opacity){
    const double newOpacity = qBound(0.0, opacity, 1.0);
    if(_wallpaperOpacity == newOpacity)
        return;
    _wallpaperOpacity = newOpacity;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::WallpaperOpacity);
}
// void ThemeManager::setWallpaperScrimAlpha(int alpha){
//     int newAlpha = qBound(0, alpha, 255);
//     if(_wallpaperScrimAlpha == newAlpha)
//         return;
//     _wallpaperScrimAlpha = newAlpha;
//     _dirty = true;
//     _saveTimer.start();
//     emit sigChanged();
// }

QString ThemeManager::wallpaperOverride()const{
    auto rgba = [](const QString& hex, int a) {
        const QColor c(hex);
        return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(a);
    };
    QString out;
    // 注意：选择器必须与主样式表 style/stylesheet.tokened.qss 里的「特异性」持平或更高。
        // 主表里这些控件的规则已带父容器作用域（2 个 id），override 只写 1 个 id 会被压住
        // —— QSS 按 CSS 特异性比较，跟书写顺序无关。
    out += "\n/* ===== wallpaper override ===== */\n";

    // ---- 区域底色：全部由表生成 ----
        // 这些region由 BackgroundWid 负责画，QSS 不能再铺色
    static const QSet<QString> kPaintedByBackground = {"main_side", "main_page", "sideBar", "list", "chat", "title", "toolbar", "send", "edit", "apply", };
    for(const SurfaceSpec& spec : surfaceSpecs()) {
        const QString color = resolveSurfaceColor(spec.colorToken);
            //不是指定区域内的组件，一般只添加遮罩不透明度
        const qreal tintOpacity = surfaceTintOpacity(spec.key);
        const int tintAlpha = qRound(qBound(0.0, tintOpacity, 1.0) * 255.0);
        const QString bg = (tintAlpha == 0) ? "transparent" : rgba(color, tintAlpha);
        const QString selectors = spec.selectors.join(QLatin1Char(','));
        if(kPaintedByBackground.contains(spec.key))
            out += QString("%1{background-color:transparent;}\n").arg(selectors);
        else
            out += QString("%1{background-color:%2;}\n").arg(selectors, bg);
    }
    /*
            写法                           翻译成人话                                     检查的是
            #con_user_item              名字叫 con_user_item 的那个控件                自身的 objectName
            ConUserItem                 类是 ConUserItem 的那个控件	                 自身的 class
            ConUserItem#con_user_item	类 ConUserItem 且名字 con_user_item 的控件	     自身两个属性：class + objectName
            ConUserItem #user_name_lb	在 ConUserItem 里面找名字 user_name_lb 的控件	名字那个控件的祖先链里有没有 ConUserItem

        关键差别就一句：
            有空格 = 在“里面”找（不含自己）；没空格 = 检查“自己”。
        */
    return out;
}

qreal ThemeManager::surfaceWpOpacity(const QString& key)const{
    if (_surfaceWpOpacitys.contains(key))
        return _surfaceWpOpacitys.value(key);

    for (const SurfaceSpec& spec : surfaceSpecs())
        if (spec.key == key)
            return spec.wpOpacity;          // 没设置过 → 用表里的默认值

    qWarning() << "[theme] 未知的区域 key:" << key;
    return 1.0;
}

void ThemeManager::setSurfaceWpOpacity(const QString& key, qreal opacity){
    opacity = qBound(0.0, opacity, 1.0);
    if (surfaceWpOpacity(key) == opacity)
        return;
    _surfaceWpOpacitys[key] = opacity;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::SurfaceWpOpacity);
}

qreal ThemeManager::surfaceTintOpacity(const QString& key)const{
    if (_surfaceTintOpacitys.contains(key))
        return _surfaceTintOpacitys.value(key);

    for (const SurfaceSpec& spec : surfaceSpecs())
        if (spec.key == key)
            return spec.tintOpacity;          // 没设置过 → 用表里的默认值

    qWarning() << "[theme] 未知的区域 key:" << key;
    return 0.0;
}

void ThemeManager::setSurfaceTintOpacity(const QString& key, qreal opacity){
    opacity = qBound(0.0, opacity, 1.0);
    if (surfaceTintOpacity(key) == opacity)
        return;
    _surfaceTintOpacitys[key] = opacity;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::SurfaceTintOpacity);
}

qreal ThemeManager::realRegionWpOpacity(const QString& key)const{
    const qreal wp = surfaceWpOpacity(key);
    return wallpaperOpacity() * wp;
}

int ThemeManager::surfaceBlur(const QString& key)const{
    if(_surfaceBlurs.contains(key))
        return _surfaceBlurs.value(key);
    for(const auto& temp : surfaceSpecs()){
        if(key == temp.key)
            return temp.blur;
    }
    return -1;
}

void ThemeManager::setSurfaceBlur(const QString& key, int blur){
    blur = qBound(-1, blur, 40);
    if(surfaceBlur(key) == blur)
        return;
    _surfaceBlurs[key] = blur;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::SurfaceBlur);
}

int ThemeManager::realRegionWpBlur(const QString& key)const{
    const int globalBlur = wallpaperBlur();
    const int regionBlur = surfaceBlur(key);

    int blur = globalBlur;
    if (regionBlur > 0) {
        // 高斯模糊的半径按平方和开根号合成，更接近"连续模糊两次"的视觉效果
        blur = qRound(std::sqrt(qreal(globalBlur) * globalBlur + qreal(regionBlur) * regionBlur));
    }
    return blur;
}

QColor ThemeManager::surfaceColor(const QString& key)const{
    if (_surfaceColors.contains(key))
        return _surfaceColors.value(key);
    for(const auto& temp : surfaceSpecs()){
        if(temp.key == key)
            return resolveSurfaceColor(temp.colorToken);
    }
    return QColor(tokens().surface);
}

void ThemeManager::setSurfaceColor(const QString& key, const QColor& color){
    if(surfaceColor(key) == color)
        return;
    _surfaceColors[key] = color;
    _dirty = true;
    _saveTimer.start();
    emit sigChanged(ThemeChange::SurfaceColor);
}

qreal ThemeManager::surfacePanelOpacity(const QString& key)const{
    if(_surfacePanelOpacitys.contains(key))
        return _surfacePanelOpacitys.value(key);
    for(const auto& temp : surfaceSpecs()){
        if(key == temp.key)
            return temp.panelOpacity;
    }
    return 1.0;
}

void  ThemeManager::setSurfacePanelOpacity(const QString& key, qreal opacity){
    opacity = qBound(0.0, opacity, 1.0);
    if(surfacePanelOpacity(key) == opacity)
        return;
    _surfacePanelOpacitys[key] = opacity;
    _saveTimer.start();
    emit sigChanged(ThemeChange::SurfacePanelOpacity);
}

WallpaperSnapshot ThemeManager::wallpaperImage(){
    if(_sourceSnapshot)
        return *_sourceSnapshot;

    WallpaperSnapshot snapshot;
    snapshot.sourceRevision = _sourceRevision;
    if(!_wallpaperPath.isEmpty()){
        QImageReader reader(_wallpaperPath);
        snapshot.layoutSize = reader.size();
        if(snapshot.layoutSize.isValid() && !snapshot.layoutSize.isEmpty()){
            // 固定解码预算，不随屏幕切换。原始尺寸单独用于逻辑布局。
            constexpr int maxRasterSide = 4096;
            const QSize limit(maxRasterSide, maxRasterSide);
            if(snapshot.layoutSize.width() > maxRasterSide || snapshot.layoutSize.height() > maxRasterSide){
                const QSize scaled = snapshot.layoutSize.scaled(limit, Qt::KeepAspectRatio);
                reader.setScaledSize(QSize(qMax(1, scaled.width()), qMax(1, scaled.height())));
            }
            snapshot.pixels = reader.read();
        }

        if(snapshot.pixels.isNull()){
            snapshot.error = reader.errorString();
        }else{
            snapshot.pixels.setDevicePixelRatio(1.0);
            snapshot.rasterRevision = ++_rasterRevision;
        }
    }

    // 失败结果同样缓存，但只对当前来源版本有效。
    _sourceSnapshot = snapshot;
    return snapshot;
}

bool ThemeManager::WallpaperFileStamp::operator==(const WallpaperFileStamp& other) const{
    return exists == other.exists && size == other.size && modified == other.modified;
}

bool ThemeManager::WallpaperCanvasKey::operator==(const WallpaperCanvasKey& other) const{
    return sourceRevision == other.sourceRevision && rasterRevision == other.rasterRevision
           && anchorSize == other.anchorSize && dpr == other.dpr && mode == other.mode && base == other.base;
}

QImage ThemeManager::wallpaperCanvas(const QSize& anchorSize, qreal dpr){
    if(anchorSize.isEmpty() || !qIsFinite(dpr) || dpr <= 0)
        return QImage();

    // 在画布缓存判定之前先拿到最新的源与位图版本。
    const WallpaperSnapshot snapshot = wallpaperImage();
    if(snapshot.pixels.isNull())
        return QImage();

    const WallpaperCanvasKey key{snapshot.sourceRevision, snapshot.rasterRevision,
                                 anchorSize, dpr, _wallpaperMode, QColor(_tokens.bg)};
    if(_canvasKey && *_canvasKey == key)
        return _canvas;

    const QSize physicalSize(qCeil(anchorSize.width() * dpr), qCeil(anchorSize.height() * dpr));
    QImage canvas(physicalSize, QImage::Format_ARGB32_Premultiplied);
    if (canvas.isNull())
        return QImage();
    canvas.setDevicePixelRatio(dpr);
    canvas.fill(key.base);

    const QSize target = wallpaperFinalSize(key.mode, snapshot.layoutSize, anchorSize);
    const QPoint offset = wallpaperPlacement(key.mode, target, anchorSize);
    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if (key.mode == WallpaperLayoutMode::Tile){
        // 画刷缩放到逻辑平铺周期，位图的解码尺寸不会改变周期。
        QBrush tile(snapshot.pixels);
        tile.setTransform(QTransform::fromScale(
            qreal(target.width()) / snapshot.pixels.width(),
            qreal(target.height()) / snapshot.pixels.height()));
        painter.fillRect(QRect(QPoint(0, 0), anchorSize), tile);
    } else {
        // 直接绘制原位图到有 DPR 的目标，省掉先缩到逻辑像素再放大的中间图。
        painter.drawImage(QRectF(offset, target), snapshot.pixels, QRectF(snapshot.pixels.rect()));
    }
    painter.end();

    _canvas = canvas;
    _canvasKey = key;
    return _canvas;
}

int ThemeManager::toneForRect(const QRect& windowRect,
                              const QSize& anchorSize,
                              qreal dpr,
                              const QString& surfaceKey){
    if(_wallpaperPath.isEmpty() || windowRect.isEmpty() || anchorSize.isEmpty())
        return -1;

    const QImage canvas = wallpaperCanvas(anchorSize, dpr);
    if(canvas.isNull())
        return -1;

    QRect physicalRect = wallpaperPixelRect(windowRect, canvas.devicePixelRatio());

    physicalRect = physicalRect.intersected(canvas.rect());
    if(physicalRect.isEmpty())
        return -1;

    QImage crop = canvas.copy(physicalRect)
                      .scaled(32, 32,
                              Qt::KeepAspectRatio,
                              Qt::SmoothTransformation);

    const QColor wallpaperAvg = averageColor(crop);
    if(!wallpaperAvg.isValid())
        return -1;

    const QColor base = surfaceColor(surfaceKey);

    const qreal wpA = qBound(0.0, realRegionWpOpacity(surfaceKey), 1.0);
    const qreal tintA = qBound(0.0, surfaceTintOpacity(surfaceKey), 1.0);

    // 和 BackgroundWid::paintEvent 的顺序一致：
    // fill(base) → drawImage(wp, opacity=wpA) → fill(tint, alpha=tintA)
    QColor effective = blendColor(base, wallpaperAvg, wpA);
    effective = blendColor(effective, base, tintA);

    return luminance(effective);
}

void ThemeManager::slot_flushPendingSave(){
    if(!_saveTimer.isActive())
        return;                 // 没有待保存的修改

    _saveTimer.stop();
    save();                     // 立即写 theme.ini
}

ThemeManager::ThemeManager(){

    _saveTimer.setSingleShot(true);
    _saveTimer.setInterval(400);
    connect(&_saveTimer, &QTimer::timeout, this, &ThemeManager::save);

    //监听++++++++++++++++++++++++++++++++++++++
    _wallpaperWatchDebounce.setSingleShot(true);
    _wallpaperWatchDebounce.setInterval(100);
    //文件通知用于及时发现修改；
    connect(&_wallpaperWatcher, &QFileSystemWatcher::fileChanged, this, [this](const QString& path){
        if(path != _wallpaperPath)
            return;
        //文件本身变过 → 下次强制推进
        _wallpaperFileChanged = true;
        _wallpaperWatchDebounce.start();
    });
    //目录通知用于发现“删了又建”并重新注册文件监听 ————> 只可能是“删了又建/改名”，靠元数据判断
    connect(&_wallpaperWatcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString&){
        _wallpaperWatchDebounce.start();
    });
    connect(&_wallpaperWatchDebounce, &QTimer::timeout, this, [this]{
        const bool force = _wallpaperFileChanged;
        _wallpaperFileChanged = false;
        refreshWallpaperFile(force);
    });
    // 兜底：应用重新激活时核验一次（网络盘可能永远收不到通知）
    if(auto* app = qobject_cast<QGuiApplication*>(QCoreApplication::instance())){
        connect(app, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state){
            if(state == Qt::ApplicationActive && !_wallpaperWatchDebounce.isActive())
                refreshWallpaperFile(false);
        });
        /*  用户切到编辑器，覆盖保存壁纸（网络盘，没发通知）
                    │  （聊天应用此时 Inactive）
            用户切回聊天应用
                    │
                    └─ applicationStateChanged(ApplicationActive)
                          └─ !debounce.isActive() → refreshWallpaperFile(false)
                                ├─ readWallpaperFileStamp()：size/mtime 变了
                                ├─ updateWallpaperWatches()：补回监听
                                └─ invalidate → emit → 重绘 → 看到新图
            */
    //监听++++++++++++++++++++++++++++++++++++++

    // 程序退出前，把还没落盘的修改立刻写入
    if(QCoreApplication* app = QCoreApplication::instance()) {
        connect(app, &QCoreApplication::aboutToQuit, this, &ThemeManager::slot_flushPendingSave);
        }
    }
}


QString ThemeManager::resolveSurfaceColor(const QString& token)const{
    if (token == QLatin1String("sideBar"))    return tokens().sideBar;
    if (token == QLatin1String("bg"))         return tokens().bg;
    if (token == QLatin1String("surfaceAlt")) return tokens().surfaceAlt;
    if (token == QLatin1String("surface"))    return tokens().surface;

    qWarning() << "[theme] 未知的 colorToken:" << token;   // 写错时能立刻看到
    return tokens().surface;
}


ThemeManager::WallpaperFileStamp ThemeManager::readWallpaperFileStamp()const{
    if(_wallpaperPath.isEmpty())
        return {};
    const QFileInfo file(_wallpaperPath);
    if(!file.isFile())
        return {};
    //**UTC 核心作用：消除时区差异，拿到一个全球统一、不带时区偏移的基准时间**
    return {true, file.size(), file.lastModified().toUTC()};
}

void ThemeManager::updateWallpaperWatches(){
    // _wallpaperWatcher.files();        当前正在监听的文件路径 ——————> 对应信号 fileChanged(path)：被监听的文件本身内容被改（或删除/替换）
    // _wallpaperWatcher.directories();  当前正在监听的目录路径 ——————> 对应信号 directoryChanged(path)：被监听的目录里的条目变化（新增、删除、改名）

    // fi.absolutePath();      // "E:/a/b"                   ← ★ 父目录（不含文件名）
    // fi.absoluteFilePath();  // "E:/a/b/chatcache_15.db"   ← 完整绝对路径

    if(_wallpaperPath.isEmpty() || _wallpaperPath.startsWith(":/"))
        return;
    // 原子替换会移除对旧文件的监听。目录监听用于发现新文件并重新注册。
    const QFileInfo file(_wallpaperPath);
    const QString directory = file.absolutePath();
    if(QDir(directory).exists() && !_wallpaperWatcher.directories().contains(directory))
        _wallpaperWatcher.addPath(directory);
    if(file.isFile() && !_wallpaperWatcher.files().contains(_wallpaperPath))
        _wallpaperWatcher.addPath(_wallpaperPath);
}

//只做失效，不 emit。顺序上让“状态先到位、再通知”，订阅者醒来读到的就是新版本。
void ThemeManager::invalidateWallpaperSource(){
    ++_sourceRevision;      // 内容代次 +1
    _sourceSnapshot.reset();
    _canvas = QImage();
    _canvasKey.reset();
}

void ThemeManager::setWallpaperSource(const QString& path){
    _wallpaperWatchDebounce.stop();
    _wallpaperFileChanged = false;                       // 旧的待处理通知作废

    const auto files = _wallpaperWatcher.files();
    const auto directories = _wallpaperWatcher.directories();
    if(!files.isEmpty())       _wallpaperWatcher.removePaths(files);      // 清旧监听
    if(!directories.isEmpty()) _wallpaperWatcher.removePaths(directories);

    _wallpaperPath  = path;
    _wallpaperStamp = readWallpaperFileStamp();
    updateWallpaperWatches();                            // 装新监听
    invalidateWallpaperSource();                         // 版本 +1、清缓存
}

void ThemeManager::refreshWallpaperFile(bool force){
    if(_wallpaperPath.isEmpty()) return;

    const WallpaperFileStamp stamp = readWallpaperFileStamp();
    updateWallpaperWatches();                            // 补注册（原子替换后）
    if(!force && stamp == _wallpaperStamp)
        return;                                          // 元数据没变 → 什么都不做

    _wallpaperStamp = stamp;
    invalidateWallpaperSource();                         // 推进版本
    emit sigChanged(ThemeChange::WallpaperImage);        // 只重绘，不重写 ini
}