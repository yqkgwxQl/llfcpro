#include "backgroundwid.h"
#include "ThemeManager.h"

#include <QPainter>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsBlurEffect>
#include <QScreen>
#include <QGuiApplication>
#include <QEvent>
#include <QWindow>
#include <QtMath>

BackgroundWid::BackgroundWid(QWidget* parent)
    :QWidget(parent){
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    connect(ThemeManager::GetInstance().get(), &ThemeManager::sigChanged, this, &BackgroundWid::slot_theme_changed);
}

void BackgroundWid::setRegions(const QVector<TotalBackgroundRegion>& total_regions){
    _regions = total_regions;
    _canvaCaches.clear();
    _subImgCaches.clear();
    update();
}

void BackgroundWid::updateBackgroundRegions(const QVector<TotalBackgroundRegion>& regions){
    for(const auto& main_region : regions){
        bool found = false;
        for(auto& r : _regions){
            if(main_region._key == r._key){
                found = true;
                r._rect = main_region._rect;
                r._subRegion = main_region._subRegion;
            }
        }
    if(!found)
        _regions.push_back(main_region);
    }
    // 子区域 rect 可能变了，材质图必须按新 rect 重建；
    // _rect 没变时，整窗切片 _canvaCaches 仍然有效。
    _subImgCaches.clear();
    update();   //将来在不改变 _bg 尺寸的情况下调用（比如侧栏宽度调整、主题切换后重算区域）
}

bool BackgroundWid::event(QEvent* event){
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (event->type() == QEvent::DevicePixelRatioChange)
        update();
#endif
    return QWidget::event(event);
}

void BackgroundWid::showEvent(QShowEvent* event){
    QWidget::showEvent(event);
    QObject::disconnect(_screenConnection);
    if(QWindow* target = window()->windowHandle()){
        _screenConnection = connect(target, &QWindow::screenChanged, this, [this](QScreen*){ update(); });
    }
}

void BackgroundWid::resizeEvent(QResizeEvent* e){
    _canvaCaches.clear();
    _subImgCaches.clear();
    QWidget::resizeEvent(e);
}

void BackgroundWid::paintEvent(QPaintEvent *event){
    const QString wallpaper_path = ThemeManager::GetInstance()->wallpaperPath();
    if(wallpaper_path.isEmpty())
        return;
    if(_regions.empty())
        return;
    const QImage full = currentWallpaperCanvas();
    QPainter painter(this);
    for(const auto& main_region : _regions){
        paintBase(main_region, painter, full);
        for(const auto& sub_region : main_region._subRegion)
            paintSub(sub_region, painter, full);
    }
}

QImage BackgroundWid::currentWallpaperCanvas(){
    const QWidget* target = window();
    const QImage full = ThemeManager::GetInstance()->wallpaperCanvas(
        target->size(), target->devicePixelRatioF());

    // 必须先取得上游画布，才能命中任何局部缓存；空画布同样能使旧像素失效。
    const qint64 key = full.isNull() ? 0 : full.cacheKey();
    if (_upstreamCanvasKey != key){
        _upstreamCanvasKey = key;
        _canvaCaches.clear();
        _subImgCaches.clear();
    }
    return full;
}

void BackgroundWid::paintBase(const TotalBackgroundRegion& region, QPainter& main_p, const QImage& full){
    const QRect region_rect = region._rect.intersected(rect());
    if(region_rect.isEmpty())
        return;
    const QColor color = ThemeManager::GetInstance()->surfaceColor(region._key);
    const qreal realWpOpacity = ThemeManager::GetInstance()->realRegionWpOpacity(region._key);
    const qreal tintOpacity = ThemeManager::GetInstance()->surfaceTintOpacity(region._key);
    int region_blur = ThemeManager::GetInstance()->realRegionWpBlur(region._key);
    if(region_blur <= 0)
        region_blur = ThemeManager::GetInstance()->wallpaperBlur();
    const QImage canva = buildCanvas(full, region_blur);

    main_p.save();

    main_p.fillRect(region_rect, color);
    main_p.setOpacity(realWpOpacity);

    if(!canva.isNull())
        main_p.drawImage(region_rect, canva, pixelRectInSlice(region_rect, full.devicePixelRatio()));
    main_p.setOpacity(1);

    QColor mask = color;
    mask.setAlpha(qRound(qBound(0.0, tintOpacity, 1.0) * 255.0));
    main_p.fillRect(region_rect, mask);

    main_p.restore();
}

void BackgroundWid::paintSub(const BackgroundRegion& region, QPainter& main_p, const QImage& full){
    const qreal dpr = full.isNull() ? window()->devicePixelRatioF() : full.devicePixelRatio();
    const QRect region_rect = region._rect.intersected(rect());  //intersected 相交
    if(region_rect.isEmpty())
        return;
    const QColor color = ThemeManager::GetInstance()->surfaceColor(region._key);
    const qreal realWpOpacity = ThemeManager::GetInstance()->realRegionWpOpacity(region._key);
    const qreal tintOpacity = ThemeManager::GetInstance()->surfaceTintOpacity(region._key);
    int region_blur = ThemeManager::GetInstance()->realRegionWpBlur(region._key);
    const qreal panelOpacity = ThemeManager::GetInstance()->surfacePanelOpacity(region._key);
    if (panelOpacity <= 0.0)
        return;     // if子区域不透明度为0，干脆直接跳过
    if(region_blur <= 0)
        region_blur = ThemeManager::GetInstance()->wallpaperBlur();

    const QRect local_rect(QPoint(0, 0), region_rect.size());
    QImage material;

    // 材质图的内容取决于：区域 key、区域绝对位置/尺寸、模糊、底色、实际壁纸透明度、遮罩、dpr。
    // panelOpacity 不参与材质计算，它只在最后整体叠加时使用。
    const QString subImgCache_key =
        QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9")
            .arg(region._key)
            .arg(region_rect.x())
            .arg(region_rect.y())
            .arg(region_rect.width())
            .arg(region_rect.height())
            .arg(region_blur)
            .arg(color.name(QColor::HexArgb))
            .arg(realWpOpacity)
            .arg(tintOpacity);

    const QString& cacheKey = subImgCache_key; // 画布变更时整体清理，DPR 已在上游键中

    if(_subImgCaches.contains(cacheKey))
        material = _subImgCaches[cacheKey];
    else{
        material = QImage(QSize(qCeil(local_rect.width() * dpr), qCeil(local_rect.height() * dpr)),
                          QImage::Format_ARGB32_Premultiplied);
        if(material.isNull()) return;
        material.setDevicePixelRatio(dpr);

        QPainter mp(&material);

        const QImage canva = buildCanvas(full, region_blur);

        // ① 底色（主题 bg）——壁纸半透明时，透出来的就是它
        mp.fillRect(local_rect, color);
        mp.setOpacity(realWpOpacity);
        //② 这里要对图做模糊处理，同时缓存模糊图; 然后将对应的模糊图画到指定region
        if(!canva.isNull())
            mp.drawImage(local_rect, canva, pixelRectInSlice(region_rect, dpr));
        // painter.drawImage(region_rect, canva, region_rect);
        //painter.drawPixmap(rect1, pixmap, rect2) ————> 从 pixmap 的 rect2 区域取出一块图像，然后绘制到当前绘图设备上的 rect1 区域。rect1和rect2大小不同会进行缩放
        //    rect1: 画笔/控件坐标（逻辑） ————> 画到控件（或 painter）的哪个逻辑矩形  rect2: 图像像素坐标（物理） ————> 从图片的哪个像素矩形取内容
        mp.setOpacity(1);
        // ③ 遮罩色，按自己的强度
        QColor mask = color;
        mask.setAlpha(qRound(qBound(0.0, tintOpacity, 1.0) * 255.0));
        mp.fillRect(local_rect, mask);
        mp.end();

        _subImgCaches[cacheKey] = material;
    }

    main_p.save();
    main_p.setClipRect(region_rect);
    main_p.setOpacity(panelOpacity);
    main_p.drawImage(region_rect, material);

    main_p.restore();
}

QImage BackgroundWid::burImage(QImage& src, int blur){
    const QRectF srcRect(0, 0, src.width(), src.height());
    QGraphicsScene scene;
    scene.setSceneRect(srcRect);
    auto* item = new QGraphicsPixmapItem(QPixmap::fromImage(src));  // 堆：scene 接管
    auto* fx   = new QGraphicsBlurEffect;                            // 堆：item 接管
    fx->setBlurRadius(blur);
    item->setGraphicsEffect(fx);
    scene.addItem(item);

    /*
        1.A R G B 32        → 4 个通道，每个 8 位，共 32 位（每像素 4 字节）
        Premultiplied     → RGB 通道"预乘"过 alpha
            预乘的意思：存进去的 RGB 值已经乘过 alpha。

        2.你想画的颜色                      普通 ARGB32 存什么                   Premultiplied 存什么
        半透明红                    (255,0,0, α=128)	(255, 0, 0, 128)	(128, 0, 0, 128) ← RGB 也乘了 128/255

        3.QImage::Format_ARGB32_Premultiplied ————> QPainter画图的最优格式
    */
    QImage out(src.size(), QImage::Format_ARGB32_Premultiplied);
        //out为透明图，作为painter的图底（自己作为图底透明，不要影响在它上面绘制的模糊图）
    out.fill(Qt::transparent);
    QPainter painter(&out);
    scene.render(&painter, QRectF(out.rect()), srcRect);
    painter.end();

    return out;
}

void BackgroundWid::setRect(QRect rect){
    _canvaCaches.clear();
    _subImgCaches.clear();
    _rect = rect;
    update();
}

QImage BackgroundWid::buildCanvas(const QImage& full, int blur){
    if(full.isNull() || _rect.isEmpty())
        return QImage();
    const auto cached = _canvaCaches.constFind(blur);
    if(cached != _canvaCaches.cend())
        return cached.value();

    const qreal dpr = full.devicePixelRatio();
    QImage slice = full.copy(wallpaperPixelRect(_rect, dpr));
    slice.setDevicePixelRatio(1.0); // 切片、模糊与源矩形都用物理像素
    if(blur > 0)
        slice = burImage(slice, qRound(blur * dpr));

    if(_canvaCaches.size() >= 6)
        _canvaCaches.clear();
    _canvaCaches.insert(blur, slice);
    return slice;
}

QRect BackgroundWid::pixelRectInSlice(const QRect& region, qreal dpr) const{
    const QRect inWindow = wallpaperPixelRect(region.translated(_rect.topLeft()), dpr);
    return inWindow.translated(-wallpaperPixelRect(_rect, dpr).topLeft());
}
/*
_rect   = (100, 50, 800, 600)        控件在窗口里的位置
region  = ( 10, 20, 300, 200)        区域在控件里的位置
步骤                  计算                                                                              结果
1. 转到窗口逻辑	(10,20) + (100,50)                                                                  (110, 70, 300, 200)
2. 转到窗口物理	round(110×1.25)=138，round(70×1.25)=88<br>round(410×1.25)=513，round(270×1.25)=338	(138, 88, 375, 250)
3. 切片起点	round(100×1.25)=125，round(50×1.25)=63                                                       (125, 63)
4. 相减           (138-125, 88-63)                                                           (13, 25, 375, 250) ← 切片里的像素块
*/

void BackgroundWid::slot_theme_changed(ThemeChange sig){
    switch(sig){
        case ThemeChange::WallpaperImage:
        case ThemeChange::WallpaperBlur:
        case ThemeChange::SurfaceBlur:
            _canvaCaches.clear();
            _subImgCaches.clear();
            break;
        case ThemeChange::SurfaceColor:
        case ThemeChange::SurfaceWpOpacity:
        case ThemeChange::SurfaceTintOpacity:
        case ThemeChange::WallpaperOpacity:
            // 这些值已经进入材质 key；清掉旧材质，避免拖动滑杆时无限积累。
            _subImgCaches.clear();
            break;
        default:
            break;
    }
    update();
}
/*
一、先搞懂 render() 的三个参数
    scene.render(&painter, target, source);
    //                    ↑目标矩形  ↑源矩形
    参数              含义              坐标系
    painter         画到哪             由 painter 决定（这里是 out 这张 400×300 的图）
    target          画到画布的哪一块        图像坐标（0,0 是 out 左上角）
    source      取场景的哪一块         场景坐标（item 摆放的坐标系）

    它的工作方式可以总结为一句话：
        把场景中 source 这块区域，缩放/平移后画到画布的 target 这块区域。
    所以：
        source 比 target 大  → 缩小
        source 比 target 小  → 放大
        两者一样大           → 1:1（我们要的）

    默认值是什么
        scene.render(&painter);   // 等价于：
        // target = painter 的整个视口（也就是 out 的 400×300）
        // source = scene.sceneRect()（整个场景的可见范围）
    你只传了 painter，另外两个都是默认值。 问题就出在这。
二、sceneRect 为什么会被模糊“撑大”
    QGraphicsScene 有个属性叫 sceneRect，表示“这个场景的有效范围”。默认值 = 所有 item 的包围盒。
    item 的包围盒本来是 (0, 0, 400, 300)，和你给的图一样大。

    但一旦挂上 QGraphicsBlurEffect，模糊会向四周扩散——为了容纳这些扩散出去的半透明像素，item 的“有效包围盒”会向外扩 radius 那么多：
        没有模糊：  (0, 0, 400, 300)
        模糊半径 10：(-10, -10, 420, 320)
        模糊半径 40：(-40, -40, 480, 380)
        而 sceneRect 跟着变成了这个更大的矩形。
三、把数字走一遍（这是关键）
    假设：图 400×300，模糊半径 10，out 也是 400×300。
    source = sceneRect() = (-10, -10, 420, 320)
    target = out 整块   = (0, 0, 400, 300)
    render 会做：
        横向缩放 = 400 / 420 = 0.952
        纵向缩放 = 300 / 320 = 0.9375
        注意这两个数不一样 → 除了缩小，还会轻微变形。

    再算位置：场景点 (x, y) 映射到画布：
    X' = (x - (-10)) * 0.952 = (x + 10) * 0.952

    于是：
    场景里的点                   画到 out 的哪里
    图片左上角 (0, 0)            (9.5, 9.4) ← 往里缩了约 10 像素
    图片右下角 (400, 300)        (390.5, 290.6) ← 也往里缩了
    结果：图片内容只占 381×281，四周空出约 10 像素的透明边，整体还略微变形。
四、画成图更容易理解
    没有模糊时（1:1，正确）=====================
    sceneRect = (0,0,400,300)              out = 400×300
    ┌──────────────────────┐          ┌──────────────────────┐
    │                      │          │                      │
    │      图片内容         │  ───▶    │      图片内容         │   1:1
    │                      │          │                      │
    └──────────────────────┘          └──────────────────────┘

    有模糊时（sceneRect 被撑大，缩小）=====================
    sceneRect = (-10,-10,420,320)          out = 400×300
    ┌────────────────────────┐        ┌────────────────────┐
    │ ░░░░░░░░░░░░░░░░░░░░░░ │        │░░░░░░░░░░░░░░░░░░░░│
    │ ░┌──────────────────┐░ │        │░┌────────────────┐░│
    │ ░│                  │░ │  ───▶  │░│                │░│  420×320
    │ ░│    图片内容       │░ │        │░│   图片内容      │░│  ↓
    │ ░│                  │░ │        │░└────────────────┘░│  400×300
    │ ░└──────────────────┘░ │        │░░░░░░░░░░░░░░░░░░░░│
    │ ░░░░░░░░░░░░░░░░░░░░░░ │        └────────────────────┘
    └────────────────────────┘
       ░ = 模糊扩散出来的半透明边缘     内容变小 + 四周多出透明边
    ░ 那块是模糊“溢出来”的部分，本来我们应该把它裁掉，但默认行为是把它也一起画进图里，于是压缩了真正的图片内容。
五、修法：把 source 和 target 都固定成“图片原始区域”
    ~~~
        const QRectF srcRect(0, 0, src.width(), src.height());

        QGraphicsScene scene;
        scene.setSceneRect(srcRect);                        // ① 场景范围固定成图片大小

        ...
        scene.render(&painter, QRectF(out.rect()), srcRect); // ② 源和目标都显式给
    ~~~
    现在：
        source = (0,0,400,300)
        target = (0,0,400,300)
        → 缩放 = 1，偏移 = 0，严格 1:1
        模糊扩散到 x<0 或 y>300 的部分会被裁掉——这正是我们想要的：我们只要图片那一块，边缘因为模糊变淡是正常现象（壁纸边缘本来也不需要“溢出”）。
*/


/*
二、三个角色：QImage / QPixmap / QPainter
    类               是什么                                             类比
    QImage	CPU 里的像素数组，可读写、可缩放、可做算法（模糊、取平均色）        一张"数据表"
    QPixmap	为显示优化的位图，可能存在显存里，画得快但不好改                一张"贴纸"
    QPainter	画笔，负责把 QPixmap/QImage/矩形/文字 画到某个"画布"上       一支笔

    分工很典型：
    读文件 → QImage（要缩放、要模糊，都是 CPU 运算）
           → 做完之后 QPixmap::fromImage()（转成贴纸，方便快速绘制）
           → QPainter::drawPixmap() 贴到控件上

    为什么不是一开始就用 QPixmap？因为 QPixmap 做缩放/模糊这类逐像素操作很慢，而且某些平台不允许直接访问像素。
+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
四种模式，一句话 + 一张图

① Fill（填充 / cover）——铺满，多的裁掉
 y = -50   ← 图片顶边（在控件外，被裁掉）
     ┌────────────────────────┐
     │                        │
     │                        │  y = 0    ← 控件上边
     │   ┌────────────────┐   │
     │   │                │   │
     │   │   能看见的部分   │   │
     │   │                │   │
     │   └────────────────┘   │
     │                        │  y = 300  ← 控件下边
     │                        │
     └────────────────────────┘
  y = 350   ← 图片底边（在控件外，被裁掉）

② Fit（适应 / contain）——完整显示，留边
图片缩放成 300×300（完整塞进 400×300），左右各留 50

 ┌────────────────────────────┐
 │        ┌──────────┐        │
 │        │          │        │
 │  留边  │ 300×300  │  留边  │
 │        │          │        │
 │        └──────────┘        │
 └────────────────────────────┘
结果矩形 QRect(50, 0, 300, 300) —— 图一定完整，但四周可能露出底色。

③ Center（居中）——不缩放，原尺寸放中间
图片仍是 600×600，比控件大，居中后四周都超出

      ┌────────────────────────┐  ← y = -150
 ┌────┼────────────────────────┼────┐ ← y = 0
 │    │                        │    │
 │    │     中间能看见的部分      │    │
 │    │                        │    │
 └────┼────────────────────────┼────┘ ← y = 300
      └────────────────────────┘  ← y = 450
结果矩形 QRect(-100, -150, 600, 600) —— 图比控件大就被裁，比控件小就露底。

④ Tile（平铺）——不缩放，重复铺
图片仍是 600×600，但按"贴瓷砖"的方式从左到右、从上到下重复

 ┌────────────────────────────┐
 │  ┌───┬───┬───┬───┬───┐     │
 │  │   │   │   │   │   │     │
 │  ├───┼───┼───┼───┼───┤     │
 │  │   │   │   │   │   │     │
 │  └───┴───┴───┴───┴───┘     │
 └────────────────────────────┘
它不靠 targetRect，而是调 p.drawTiledPixmap(rect(), pm) —— 所以 targetRect 里 case Tile 直接返回整块 (0,0,400,300)，具体平铺交给绘制函数。
+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
三、QPainter 必备的 8 个调用
    QPainter p(this);                 // ① 构造：把 this（当前控件）当画布
    p.fillRect(rect(), QColor(...));  // ② 填满矩形（不透明覆盖）
    p.setOpacity(0.6);                // ③ 之后所有绘制都按 60% 透明
    p.drawPixmap(targetRect, pm);     // ④ 把 pm 缩放画进 targetRect
    p.drawPixmap(QPoint(x,y), pm);    // ⑤ 原尺寸，左上角对齐 (x,y)
    p.drawTiledPixmap(rect(), pm);    // ⑥ 平铺（小图铺满整块）
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);  // ⑦ 缩放时平滑
    p.save(); p.restore();            // ⑧ 保存/恢复画笔状态（opacity、clip、transform）
+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

缩放：QImage::scaled() 的三种模式（M3 最容易搞混）
    ```
        QImage::scaled(size, aspectMode, transformMode)
        aspectMode                      行为                      用在哪
        IgnoreAspectRatio           强行拉成目标尺寸，会变形        不建议用于壁纸
        KeepAspectRatio             保持比例完整                  放进目标框，留边	"适应/contain"模式
        KeepAspectRatioByExpanding	保持比例                     铺满目标框，超出裁掉	"填充/cover"模式（M3 默认）
    ```
举个具体例子，帮你建立数字感：

    控件 400×300，图片 1000×1000
    KeepAspectRatio          → 缩成 300×300，两边各留 50 的空
    KeepAspectRatioByExpanding → 缩成 400×400，上下各超出 50
    transformMode 用 Qt::FastTransformation（快、有锯齿）或 Qt::SmoothTransformation（慢一点、平滑）。壁纸用 Smooth。

++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    1.size()	这个控件自己的尺寸（宽×高）
    window()	包含这个控件的最近一个"窗口"（顶层窗口对象指针）
    2.window()
        Qt 的定义：从当前控件往上找，第一个"是窗口"的祖先（有 Qt::Window 标志，或者干脆没有父控件）。
    你的控件树是：
        MainWindow                        ← QMainWindow
        └─ ChatDialog                     ← QDialog（有 parent = MainWindow）
           ├─ side_bar                    ← 左侧栏，宽约 56+
           └─ stackedWidget
              └─ ChatPage                 ← 你 new BackgroundWid(this) 的 this
                 └─ BackgroundWid         ← 调用 size()/window() 的地方
        BackgroundWid 不是窗口 → 往上看 ChatPage → 不是 → stackedWidget → 不是 → ChatDialog 停了
    3.谁                             典型值
    window()->size()            ChatDialog 客户区（含左侧栏）	656 × 615（chatdialog.ui 里写的）
    size()                      仅右侧 ChatPage	约 600 × 615（656 减去 side_bar 宽）


*/