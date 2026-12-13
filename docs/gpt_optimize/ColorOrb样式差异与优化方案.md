# ColorOrb 样式差异与优化方案

核对日期：2026-12-09。范围为色彩页的主题色预览球及其所在卡片，依据当前工作区、用户提供的两张截图，以及 `dsh-any-background` 提交 `240a2d7` 的公开源码。本次为静态分析和参数换算，未对 Qt 控件重新编译或截图。

## 1. 结论

图 2 已经实现了外环、主题色底、高光和暗部。与图 1 的主要差异来自 **高光范围缩小了一半以上、球体缺少有偏移的柔和外投影、白色卡片放大了深色薄环的对比度**。这三项比换一个主色或改动画速度更影响画面。两图使用的主题色都是 `#4B4C3D`，该色可以继续作为第一轮对照样本。

图 1 的球体轮廓目测偏圆角方形，但核对到的公开样式仍将等宽高球体设置为 `border-radius: 50%`。截图中的轮廓究竟来自宿主样式、截图对应的另一版本，还是暗色投影与底板造成的视觉边界，单凭截图无法定论。先在同一底板下核对圆形的光影效果，再决定是否采用 LLFCChat 自己的圆角轮廓。 [参考组件结构](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/pages/ColorPage.tsx#L59-L78) · [参考样式](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/ui.css.ts#L45-L62)

## 2. 逐项原因

| 部位 | 当前 Qt 实现 | 对图 2 的影响 |
| --- | --- | --- |
| 球体高光 | `QRadialGradient` 半径给了球宽的 `0.44`，透明停止点又取半径的 `0.44`。有效半径是 `0.1936W`，当前球宽约 `95`，约 `18.4` 个逻辑像素。 | 左上角形成一个集中小亮点。参考 CSS 的 `44%` 以最远角圆的半径为基准，圆心位于 `32% / 28%` 时，该半径约为 `0.990W`，有效淡出距离约 `0.436W`，在同尺寸下约 `41–42` 个逻辑像素。图 1 的左上区域因此更像一整片漫反射。 |
| 暗部和外投影 | 当前从球内靠下的一个点画黑色径向渐变，峰值 `alpha=40`。球外没有颜色层。 | 暗部围绕该点扩散，底缘缺少沿轮廓向内收的暗边。参考另有向下偏移的半透明主题色外投影，以及沿球体底缘的柔和内阴影。少了外投影以后，球和卡片之间没有柔和过渡。 |
| 旋转外环 | 当前以两个椭圆做 3 个逻辑像素宽的 `OddEvenFill` 环，渐变峰值直接用 `_color`。抗锯齿柔化的是路径边缘。 | 外环宽度和 7 秒一圈已经接近参考。参考的径向遮罩内侧还有约 1 个 CSS 像素的淡入过渡，整个环另乘约 `0.9` 的透明度。深橄榄色落在白底时，当前硬边外环更显眼。 |
| 卡片底板 | `#color_orb_wid` 使用 `@surface@`，默认主题该令牌为白色。外面是普通 `QScrollArea`。 | 同一个低饱和主题色在白底上的对比度更强。图 1 的球、卡片和周围界面属于接近的暗橄榄色系，外环和阴影容易融入。若以后做透明卡片，还要核对滚动区 viewport 与 content 的实际底色。 |
| 布局比例 | 组件固定 `118×118`。父水平布局四边距为 0，间距为 5，右侧 `widget_11` 还没有同卡片内的主题色摘要。 | Qt 已用了和参考 CSS 相同量级的逻辑外框。差异更多来自卡片留白及右侧配重。图 2 中组件几乎贴着卡片边，而图 1 给球周围留了光影空间，右侧还有 HEX、HSL 和按钮。截图未标明 DPR，不能用截图物理像素反推应把 Qt 控件整体放大。 |

本地入口：[ColorOrb 绘制](../../client/llfcchat/setting/theme_page/colororb.cpp) · [色彩页布局](../../client/llfcchat/setting/theme_page/colorpage.ui) · [卡片 QSS](../../client/llfcchat/style/stylesheet.tokened.qss#L566) · [默认主题令牌](../../client/llfcchat/theme/ThemeTokens.h#L116)。渐变定义：[Qt QRadialGradient](https://doc.qt.io/qt-6/qradialgradient.html#details) · [CSS radial-gradient](https://developer.mozilla.org/en-US/docs/Web/CSS/Reference/Values/gradient/radial-gradient#values)。

### 为什么 `44%` 会得出两个数

以 `W` 为球宽，球为正方形包围盒，圆心到最远角是右下角，横向距离 `0.68W`、纵向距离 `0.72W`。CSS 使用默认的 `farthest-corner`，所以终止圆的半径为 `hypot(0.68W, 0.72W)`。CSS 的透明停止点落在这个半径的 `44%`。当前 Qt 则先把终止圆半径设为 `0.44W`，然后在其 `44%` 处透明。Qt 侧可以用 `radius = 0.44W` 配合透明停止点 `1.0`，用一个尺度近似表达参考的淡出范围。

## 3. 建议方案与改动顺序

### 第一步：把球体光影调对

1. **固定对照条件。** 先用 `#4B4C3D` 与固定的外环相位，在白底和暗橄榄底分别对照。初样沿用约 `118×118` 的外环框和约 `95–96` 的球体宽度，一个 `QPainterPath` 作为球体的填充与裁切边界。
2. **拉开高光。** 保留球体左上 `(0.32W, 0.28H)` 的光源位置，Qt 渐变半径取约 `0.44W`，停止点 `1.0` 完全透明。中心可先保留白色 `alpha=128`。如果最亮处仍过硬，再试一个中间停止点降低中段亮度。先校准范围，再调峰值。
3. **重做球内暗部。** 第一版可把底部约 `25–35%` 做成由浅到深的黑色线性渐变，终点 `alpha≈40`，裁切到球体路径。若需要更强的凹边感，再把暗色轮廓蒙版模糊后裁进球体，重点压暗底缘与下侧边。保持中央大部分区域接近主色。
4. **增加向下的柔和外投影。** 在球体下方先画一层同色且低透明度的软阴影。可以从 `8–12` 个逻辑像素的向下偏移和 `12–18` 个像素的柔化范围起调。Qt 的低成本试验可用椭圆径向渐变，后续若改成圆角轮廓，可使用带透明边距的离屏蒙版。外投影的像素须落在控件绘制范围内，单独加父布局边距无法解除子控件裁切。若扩大控件绘制范围，同时补偿球体和外环的相对位置，维持它们的视觉尺寸。
5. **最后才减弱环。** 保留现有 `QPropertyAnimation` 和按可见性启停的逻辑。暗底先试参考的约 `90%` 峰值，浅底按观感降低外环整体透明度。软边需要时可以叠一层较淡的宽环。比较不同实现时先冻结动画，并统一起始角度；颜色、透明度、相位分别调。

建议绘制顺序为外投影、外环、球体底色、球内暗部、左上高光。每一层最好能在调试时临时关闭，方便区分轮廓和阴影。第一轮用 `QPainter` 原生渐变即可。若采用模糊后的离屏图层，按尺寸、颜色、DPR 缓存静态图，在输入改变时更新，无需随外环逐帧重算。使用 `Format_ARGB32_Premultiplied` 的 `QImage` 时，按物理像素分配并设置正确的 DPR，避免把逻辑坐标同时乘两遍。 [Qt QPainterPath](https://doc.qt.io/qt-6/qpainterpath.html)

### 第二步：让卡片正确承载球体

- 在 `colorpage.ui` 的 `horizontalLayout_3` 上给 `color_orb_wid` 约 `14–18` 的四边距，左右间距先取 `18–24` 个逻辑像素。让左侧展示区保有投影范围，右侧 `widget_11` 伸展。将当前颜色标题、HEX 与 HSL 摘要放在右侧后，再判断整张卡片的视觉平衡。
- 保留当前浅色设置页时，用现有主题令牌控制卡片背景，外环在浅底上应更弱。如果需要图 1 那种暗色环境，可先只给这一张预览卡做独立的低饱和深色底，并配套可读的文字和边框。截图里透出的宿主内容属于设置窗口层，不能靠 `ColorOrb::paintEvent()` 产生。以后若做真实透明卡，再检查 viewport、content 和卡片底色的叠放，可对照项目已有的 `TransparentScrollArea`。 [卡片 QSS](../../client/llfcchat/style/stylesheet.tokened.qss#L566) · [透明滚动区](../../client/llfcchat/general/transparentscrollarea.cpp)
- 看过同底板和同尺寸下的圆形效果后再决定形状。若希望更接近截图里偏方的观感，可给 LLFCChat 自己的球体用 `addRoundedRect`，从短边 `0.32–0.38` 的绝对圆角半径开始试。高光、暗部和投影使用同一轮廓，外环仍可保持圆形。只有普通圆角矩形的几何仍不合适时，再考虑连续曲率的自定义路径。

### 第三步：接入真实主题色

目前 `ColorPage` 构造函数只给球体写死 `#4B4C3D`。把这颜色留作视觉调试样本，在功能接线时让颜色模型存储用户选择的原始 `QColor`，由它统一更新预览球、HEX 和 HSL。`ThemeManager::setAccent()` 会用 `tokensForAccent()` 派生颜色，`accentFill` 对亮度有钳位，适合做控件强调色。预览应读原始选择色，以免球体颜色和 HEX 不一致。

当前 `tokensForAccent()` 从默认令牌开始生成，主要重算强调相关字段，`setTokens()` 也没有启动保存定时器。接入实时色轮前，单独核对是否要保留用户已有的主题令牌、是否要保存原始主色，以及是否需要把高频拖动的全局 QSS 刷新合并。先实现局部预览同步，再接全局应用和持久化。 [ColorPage 初始化](../../client/llfcchat/setting/theme_page/colorpage.cpp) · [主题令牌派生](../../client/llfcchat/theme/ThemeTokens.h#L161) · [ThemeManager 更新](../../client/llfcchat/theme/ThemeManager.cpp#L244)

## 4. 验收清单

- `#4B4C3D` 同尺寸、同底板、同动画相位做前后截图。左上高光应是宽而柔的过渡，球体中央仍能读出主题色，下缘有连续暗部，外投影没有平直的裁切边。
- 先看浅底和暗底，再分别试亮色、深色和中性灰。浅底的外环不应比球体更抢眼，深底的投影保有层次，亮色高光没有成片发白。
- 在 Windows 的 100%、125%、150% 缩放下核对球体与外环同心、细环无明显台阶、切换主题页后动画只有可见时运行。调完第一阶段只需编译 Qt 客户端验证视觉效果。
- 接入真实颜色后，验证球体与 HEX/HSL 用同一个原始值。若同时启用持久化，再验证重开设置页和重启客户端后颜色一致。

## 5. 第二轮分析：把球体从正圆改为平滑圆角轮廓

核对依据为最新两张截图和当前工作区的 `colororb.cpp`。本节给出形状调整方案，前文保留第一轮的光影分析。

### 5.1 为什么调整了光影，球体仍是正圆

最新实现已扩大高光半径，加入底部线性暗部和外投影。决定球体外轮廓的代码仍是 `orbPath.addEllipse(orbRect)`。`orbRect` 由居中的正方形 `outer` 等距内缩得到，因此该椭圆必然是正圆。其后 `setClipPath(orbPath)` 将所有内部绘制限制在圆内，底色、暗部和高光又各自调用一次 `drawEllipse(orbRect)`。只改裁切路径时，三个椭圆仍填不到圆角方形多出来的肩部。要一起改的是 **裁切边界和三个内部图层的填充边界**。外环由另一条 `annulus` 路径绘制，可以独立选择形状。 [最新球体绘制](../../client/llfcchat/setting/theme_page/colororb.cpp#L107-L161)

### 5.2 截图测到的轮廓差异

在原图中沿球体的右边和下边取样，用相邻像素 RGB 变化最大的点估计边界。两球的包围盒都接近 `120×120` 个截图像素，差别集中在从边中点过渡到角部的区域。

| 与边中点的沿边距离 | 图 1 边界距中心 | 图 2 边界距中心 |
| --- | --- | --- |
| `0 px` | 约 `60 px` | 约 `59 px` |
| `30 px` | 约 `56 px` | 约 `51 px` |
| `40 px` | 约 `52 px` | 约 `43 px` |
| `50 px` | 约 `42 px` | 约 `31 px` |

图 1 在肩部比等宽圆形更饱满。在约 18 个边界样点上，圆角正方形和超椭圆都能把估计误差降到约 `1 px` 内。圆角正方形的拟合半径约为**边长的 `37%`**。用等轴超椭圆拟合，指数约为 **`2.8`**，圆的指数则是 `2`。这是截图测量得出的可用起点，受抗锯齿、底板和边缘对比度影响。公开参考 CSS 的球体仍定义为 `border-radius: 50%`，截图足以确定视觉目标，无法据此确认参考宿主实际用了哪条路径。 [参考样式](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/ui.css.ts#L54-L58)

### 5.3 首选方案：同一条圆角路径画完球体

保留现有 `orbRect`、两个渐变的坐标和外环动画。用 `addRoundedRect()` 生成主体，绝对圆角半径从 `0.37 × 短边` 开始。三个内部图层依次用同一条路径填充。下面是 `paintEvent()` 球体段的替换思路，`innerShade` 和 `highlight` 沿用已经定义好的渐变。

```cpp
const qreal cornerRadius = qMin(orbRect.width(), orbRect.height()) * 0.37;

QPainterPath bodyPath;
bodyPath.addRoundedRect(orbRect, cornerRadius, cornerRadius, Qt::AbsoluteSize);

p.fillPath(bodyPath, QBrush(_color));
p.fillPath(bodyPath, QBrush(innerShade));
p.fillPath(bodyPath, QBrush(highlight));
```

- 移除球体段原有的圆形裁切和三个 `drawEllipse(orbRect)`。`fillPath()` 已限定填充范围。角半径越接近短边的 `50%` 越圆，越小则直边越明显。可用 `0.35`、`0.37`、`0.39` 三个值做小范围对照。
- 保留外环的两个 `addEllipse()`。主体四肩外扩后，要看**对角线处的最小间距**。以当前 `orbRect` 宽 `95`、外环内半径约 `55.5` 个逻辑像素估算，`0.37` 候选的主体与外环在对角处剩约 `3` 个逻辑像素。若某个动效相位下显得太挤，可以先把球体边框每边再内缩约 `1` 个逻辑像素，再看整体比例。
- 第一轮对照先冻结或隐藏外环，保留同一个浅色底和当前光影。确认实色轮廓后再恢复外环。若此时影子显得和主体脱节，再让外投影使用主体路径生成柔化蒙版。当前压扁的椭圆投影在 `117` 个逻辑像素的外框下，中心竖线只到球心下方约 `34`，而球体底边在约 `47.5`，该方向的投影主要被主体覆盖。调投影时给控件预留实际可绘制的底部空间。

[Qt `addRoundedRect()`](https://doc.qt.io/qt-6/qpainterpath.html#addRoundedRect) · [Qt `fillPath()`](https://doc.qt.io/qt-6/qpainter.html#fillPath)

### 5.4 备选方案：用超椭圆让四边连续过渡

如果 `0.37` 的圆角正方形仍能看出直边接圆弧的转折，可以把 `bodyPath` 换成等轴超椭圆。以球心为原点、包围盒半宽与半高为 `a`、`b`，轮廓满足下面的关系。

```text
|x/a|^n + |y/b|^n = 1
n = 2.8 作为本轮截图的起始值
```

可用四个对称象限的采样点生成闭合 `QPainterPath`。采样时可以按各象限内坐标分段生成点，在靠近坐标轴的位置交换由横坐标求纵坐标的方向，减少轴附近过长的折线。也可以用多段三次 Bézier 逼近。坐标仍基于 `orbRect` 的逻辑尺寸，维持当前 `QPainter::Antialiasing`。若使用采样路径，只有 `orbRect` 或指数变化时才需重建，外环每帧转动可以复用旧路径。 [Qt `QPainterPath`](https://doc.qt.io/qt-6/qpainterpath.html)

### 5.5 本轮验收

1. 先给主体纯色填充并暂时隐藏外环，比较同尺寸的浅底截图。主体在水平、垂直方向接近等宽，四肩比原圆更饱满，底色可以一直覆盖到新轮廓。
2. 再打开高光和暗部。角部随主体一起着色，边缘没有圆形残影。最后打开外环，在多个动画相位核对对角仍有空隙。
3. 用 Windows `100%`、`125%`、`150%` 缩放核对边缘抗锯齿和外环间距。先验收 `0.37` 的圆角方案，只有转折仍明显时才进入超椭圆方案。

## 6. 第三轮分析：外环的渐隐弧与球体柔影

本节的图 1 指最新的插件截图，图 2 指最新的 Qt 截图。最新 Qt 主体已经用 `bodyPath.addRoundedRect()` 绘制，实际圆角系数是 `0.28`。下面只讨论它外面的绘制层。参考仓库 `main` 与前文固定提交 `240a2d7` 在所核对的环和球体投影规则上相同。 [当前 Qt 绘制](../../client/llfcchat/setting/theme_page/colororb.cpp#L38-L118) · [参考 `main` 样式](https://github.com/Tkingxiao/dsh-any-background/blob/main/src/client/components/ui.css.ts#L54-L58) · [固定提交的参考样式](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/ui.css.ts#L54-L58)

### 6.1 图 1 中两种外缘各是怎么画的

**旋转层是两段首尾渐隐、内缘带羽化的圆弧。** `ColorPage.tsx` 在同一个容器下分别创建 `.dab-orb-ring` 和 `.dab-orb`。环覆盖整个正方形容器，`border-radius: 50%` 把它的外边界裁成圆。锥形渐变负责角度方向的透明度，径向遮罩负责从圆心向外的透明度。两个方向的 alpha 相乘，最后乘环元素的 `0.9` 整体透明度。 [组件结构与色值](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/pages/ColorPage.tsx#L32-L36) · [环和球是两个元素](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/pages/ColorPage.tsx#L59-L64) · [CSS 遮罩规则](https://developer.mozilla.org/en-US/docs/Web/CSS/Reference/Properties/mask-image)

- **沿周向**，第一段从 `30%` 透明开始，在 `46%` 最强，再到 `62%` 消失。第二段从 `76%` 到 `100%`，在 `90%` 最强。两段分别覆盖约 `115°` 和 `86°`，形状呈现为中段清楚、两端变淡的弧。角度渐变没有改变环的几何宽度，越接近透明端，越少的径向像素能看出来，所以视觉上像在收尖。
- **沿半径**，设外半径为 `R`，`r ≤ R−3.5px` 全透明，从 `R−3.5px` 到 `R−2.5px` 用 `1px` 淡入，其余到 `R` 保持遮罩全可见。`R` 外由圆形边界裁掉。这里的黑色遮罩表示 alpha 全开，最终弧线仍是主题色。动画以 `7s` 为周期旋转环元素，径向遮罩具有圆对称性，转动中形状本身保持稳定。
- **更宽、更柔的外缘**来自 `.dab-orb` 自己的同色 `box-shadow`。其外投影向下偏移 `16px`，参考模糊值为 `36px`，扩张值为 `−10px`，源颜色以主色约 `50%` 的 alpha 参与。投影沿球体轮廓向外散开，同时被球体遮住中间部分。它与旋转层叠在一起，截图里就会出现一段边界更宽、更接近球体轮廓的暗带。底部内阴影属于球体内部。单张截图无法锁定外环的动画相位或宿主的最终合成样式。 [参考环和投影](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/ui.css.ts#L54-L58) · [CSS 阴影参数](https://developer.mozilla.org/en-US/docs/Web/CSS/Reference/Properties/box-shadow)

### 6.2 为什么图 2 更像两段薄扇区

| 因素 | 当前 Qt 路径 | 对图 2 的影响 |
| --- | --- | --- |
| 径向边缘 | 两个椭圆相减，固定 `4px` 宽，使用 `OddEvenFill`。 | 任一有颜色的角度都占同一圈环带。抗锯齿只在轮廓像素处平滑边缘，环内缺少独立的 `1px` 羽化。 |
| 周向淡出 | `QConicalGradient` 已经使用与参考相同的两个峰和透明区间。 | 已有两端渐隐，继续调整停止点只能改变弧长和峰值位置。Qt 的渐变停止点按逆时针展开，若要逐帧对照 CSS，应先对齐起始角和转向。 |
| 底板对比 | Qt 峰值约为 `230 / 255 × 0.90 ≈ 0.81`，截图底板接近 `#D3D7D4`。 | `#4B4C3D` 落在浅色底板上很醒目。图 1 卡片空白处抽样约为 `#515241`，与主题色的三个通道只差约 `(6, 6, 4)`。图 2 的浅底与同一主色相差约 `(136, 139, 151)`，足以让薄弧像描边一样抢眼。截图取样只反映局部颜色。 |
| 球外阴影 | 当前画一个向下 `8px`、纵向压到 `0.58` 的径向渐变椭圆。 | 外框宽 `117` 个逻辑像素时，阴影在中心竖线上最多到球心下方约 `34px`，主体底边却在下方约 `45.5px`。这个方向上的阴影被主体覆盖，球下方主要只剩高对比度外环。 |

[本地阴影和环实现](../../client/llfcchat/setting/theme_page/colororb.cpp#L44-L105) · [Qt 锥形渐变](https://doc.qt.io/qt-6/qconicalgradient.html#details)

### 6.3 Qt 方案，按三步逐层对照

**第一步：先对齐底板和相位。** 以 `#4B4C3D` 冻结外环角度，用同一尺寸在两种底板上对照。可临时把预览卡片设到接近 `#515241`，观察现有圆弧在低对比环境下的形态。正式实现如果保留浅底，可以先试 `0.08–0.15` 的外环**峰值有效 alpha**，或者把环色向卡片底色混合后保持较高 alpha。任选一种做测试，避免同时削弱两次。色值随主题变化时，在浅底和深底上校准环相对于球体的可见程度。

**第二步：给圆弧的内缘加径向 alpha 遮罩。** 可以保留当前 `QConicalGradient` 的角度 stops，把厚度控制移到一张透明 `QImage` 上。先用角度渐变画满抗锯齿圆盘，再用 `CompositionMode_DestinationIn` 乘上径向遮罩，最后将离屏图画回控件。离屏图按 `DPR` 分配物理尺寸，但路径与停止点仍使用逻辑像素。`DestinationIn` 只在离屏图内使用，防止把控件上已画好的背景或阴影一并擦掉。 [Qt 合成模式](https://doc.qt.io/qt-6/qpainter.html#CompositionMode-enum)

下面是外环段的示意。它沿用现有构建好的 `ring`，在 `outer.width() > 7.0` 的正常绘制尺寸下使用。现有 `ringColor.alpha()` 是 `230`，这个示例中的 `0.90` 会得到约 `0.81` 的最终峰值。按参考比例对照时，先把峰值 stop 的颜色 alpha 设置为 `255`，再在最后一层使用 `0.90`。浅底模式按第一步另行选有效峰值。

```cpp
const qreal diameter = outer.width();
const qreal radius = diameter * 0.5;
const qreal dpr = devicePixelRatioF();
const QRectF localRect(0, 0, diameter, diameter);
const QPointF center = localRect.center();

QImage ringLayer(qCeil(diameter * dpr), qCeil(diameter * dpr),
                QImage::Format_ARGB32_Premultiplied);
ringLayer.setDevicePixelRatio(dpr);
ringLayer.fill(Qt::transparent);

QConicalGradient angular = ring;
angular.setCenter(center);

QRadialGradient mask(center, radius);
mask.setColorAt(0.0, Qt::transparent);
mask.setColorAt((radius - 3.5) / radius, Qt::transparent);
mask.setColorAt((radius - 2.5) / radius, Qt::black);
mask.setColorAt(1.0, Qt::black);

{
    QPainter layerPainter(&ringLayer);
    layerPainter.setRenderHint(QPainter::Antialiasing);
    layerPainter.setPen(Qt::NoPen);
    layerPainter.setBrush(QBrush(angular));
    layerPainter.drawEllipse(localRect);
    layerPainter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
    layerPainter.fillRect(localRect, QBrush(mask));
}

p.save();
p.setOpacity(0.90);
p.drawImage(outer.topLeft(), ringLayer);
p.restore();
```

正式接入时，遮罩只取决于外框尺寸与 DPR，可以缓存。环的亮段随 `_ringAngle` 更新，球体静态柔影只在路径、颜色、尺寸或 DPR 变化时重新生成。

**第三步：将宽的暗带交给独立的主体投影。** 用当前 `bodyPath` 的轮廓建立阴影蒙版，按需要把阴影源形状向内缩约 `8–10` 个逻辑像素，再向下平移约 `12–16` 个逻辑像素。给离屏图四周留出模糊外扩空间，对 alpha 做宽而柔的扩散，最后着上主题色。参考 CSS 的 `36px` 是 CSS blur 参数，Qt 模糊接口应在同尺寸截图上校准。绘制时单独控制这层的不透明度，保持主体阴影和外环亮段可分别开关。参考 DOM 中球体元素在环之后，若要对照其叠层，可依次画外环、球体投影、球体主体及内部光影。决定投影范围后，确认阴影的最终可见区落在 `ColorOrb` 的绘制范围。若需要更宽的画布，应把环的 `outer` 与整个控件尺寸解耦，避免为腾出阴影边距而把环和主体同时放大。 [参考绘制层次](https://github.com/Tkingxiao/dsh-any-background/blob/240a2d716166ba686cec206b0007867f0d87dff8/src/client/components/pages/ColorPage.tsx#L59-L64)

### 6.4 如何确认调对了

1. **只显示环。** 固定角度，在浅底和暗底各看一遍。两段弧仍沿圆周分布，内缘在约 `1` 个逻辑像素内淡入，弧端沿角度逐渐消失。调整峰值透明度，让它成为轮廓上的细节。
2. **隐藏环，只显示主体与投影。** 主体下方和两侧应能看到一层模糊的轮廓过渡。改变环的角度，这层投影仍保持在原位。底边无平直裁切。
3. **恢复全部图层。** 对比 `100% / 125% / 150%` 缩放以及多个动画相位。注意当前 `0.28` 圆角的四肩比上一轮 `0.37` 更外扩，以 `117` 外框和 `91` 主体宽估算，旧 `4px` 环与主体最近处约 `0.7` 个逻辑像素。新遮罩可在该处再软化一点，若仍显拥挤，再把主体每侧内缩 `1–2` 个逻辑像素。

以上为对参考源码、当前 Qt 源码和截图的核对及实施建议，未改动或重新编译控件。

## 7. 隔离预览版的实际代码与解析

以下代码逐段摘自已编译的隔离副本。实际修改集中在 ColorOrb 的两个文件。预览程序和它的 CMake 入口是隔离目录内单独的录制辅助文件。工作区中的 `colororb.cpp`、`colororb.h` 仍是用户版本，隔离改动尚未应用。 [隔离版实现](../../client/llfcchat/build/colororb-preview-v1/src/client/llfcchat/setting/theme_page/colororb.cpp) · [隔离版头文件](../../client/llfcchat/build/colororb-preview-v1/src/client/llfcchat/setting/theme_page/colororb.h) · [动态对照](../../client/llfcchat/build/colororb-preview-v1/ColorOrb-preview.gif)

### 7.1 文件改了哪些部分

- `colororb.cpp` 增加下列 Qt 头文件，在匿名命名空间定义尺寸常量、外环透明度、外环绘制及静态投影生成函数。旧的双椭圆硬环和压扁的径向渐变投影由这两个新绘制层接替。
- `colororb.h` 新增 `#include <QImage>` 与五个私有缓存成员。缓存键包括主体矩形、控件尺寸、主题色和 DPR。控件仍使用原有的 `ringAngle` 属性、七秒一圈的 `QPropertyAnimation` 以及显示时开始、隐藏时停止的逻辑。

`colororb.cpp` 使用的新增头文件及相邻的 `QLinearGradient` 头文件如下。

```cpp
#include <QGraphicsBlurEffect>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QLinearGradient>
#include <QtMath>
```

`colororb.h` 在 `_color` 后加入的成员如下。

```cpp
    QImage _shadowLayer;
    QRectF _shadowRect;
    QSize _shadowSize;
    QColor _shadowColor;
    qreal _shadowDpr = 0.0;
```

### 7.2 给投影留空间，保留现有主体比例

```cpp
constexpr qreal RingSize = 118.0;
constexpr qreal BodyInset = 13.0;
constexpr qreal CornerRatio = 0.28;
constexpr qreal SidePadding = 12.0;
constexpr qreal VerticalPadding = 16.0;

QSize ColorOrb::sizeHint()const{
    return QSize(qCeil(RingSize + 2 * SidePadding),
                 qCeil(RingSize + 2 * VerticalPadding));
}
```

`sizeHint()` 从 `118×118` 调到 `142×150` 个逻辑像素，为外环周围留出横向各 `12px`、纵向各 `16px` 的绘制空间，方便阴影向外衰减。绘图时 `side` 最大仍为 `118`，因此在预览尺寸下，外圆包围盒为 `117×117`，向内各缩 `13px` 后的主体为 `91×91`。原版和预览版用于录制的主体尺寸相同，绝对圆角半径仍为 `91 × 0.28`。在更窄的父布局中，圆环会先扣掉边距再缩小。这个布局行为需要随正式应用在窄窗口下核对。

### 7.3 根据卡片底色调节弧线的峰值透明度

```cpp
qreal ringOpacity(const QColor& accent, const QColor& background){
    const int contrast = qMax(qAbs(accent.red() - background.red()),
                       qMax(qAbs(accent.green() - background.green()),
                            qAbs(accent.blue() - background.blue())));
    return qBound(0.08, 18.0 / qMax(1, contrast), 0.90);
}
```

1. 取主题色与卡片底色在 RGB 三个通道上的最大绝对差，作为此处的简易对比度估算。
2. 用 `18 / contrast` 决定弧线峰值，再限幅到 `0.08–0.90`。分母至少为 `1`。例如主色是 `#4B4C3D` 时，浅底 `#D3D7D4` 的最大通道差是 `151`，得到约 `0.119`。暗底 `#515241` 的最大通道差是 `6`，限幅后得到 `0.90`。暗底中两种颜色本身很接近，因此弧线仍然较弱。
3. `paintEvent()` 从父控件的 `palette()` 和 `backgroundRole()` 读卡片颜色。离屏测试已在真实 `ColorPage` 的卡片上确认样式表里的 `#D3D7D4` 可以读到。如果以后卡片改成透明壁纸，调节依据仍是调色板颜色，透明卡片实际合成出来的背景需要另行验证。

### 7.4 外环用角度渐变与径向遮罩合成

```cpp
void paintSoftRing(QPainter& painter, const QRectF& outer, QColor color,
                   qreal angle, qreal opacity, qreal dpr){
    const qreal diameter = outer.width();
    const qreal radius = diameter * 0.5;
    const QRectF bounds(0, 0, diameter, diameter);
    const QPointF center = bounds.center();
    const int pixels = qCeil(diameter * dpr);
    QImage layer(pixels, pixels, QImage::Format_ARGB32_Premultiplied);
    layer.setDevicePixelRatio(dpr);
    layer.fill(Qt::transparent);

    color.setAlpha(255);
    QColor clear = color;
    clear.setAlpha(0);
    QConicalGradient angular(center, angle);
    angular.setStops({{0.00, clear}, {0.30, clear}, {0.46, color},
                      {0.62, clear}, {0.76, clear}, {0.90, color},
                      {1.00, clear}});

    QRadialGradient mask(center, radius);
    mask.setStops({{0.0, Qt::transparent}, {(radius - 3.5) / radius, Qt::transparent},
                   {(radius - 2.5) / radius, Qt::black}, {1.0, Qt::black}});
    {
        QPainter layerPainter(&layer);
        layerPainter.setRenderHint(QPainter::Antialiasing);
        layerPainter.setPen(Qt::NoPen);
        layerPainter.setBrush(angular);
        layerPainter.drawEllipse(bounds);
        layerPainter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        layerPainter.fillRect(bounds, mask);
    }

    painter.save();
    painter.setOpacity(opacity);
    painter.drawImage(outer.topLeft(), layer);
    painter.restore();
}
```

1. **角度渐变负责弧段。** 七个停止点沿用原来的分布，两个峰值仍在 `0.46` 和 `0.90`。离屏图以左上角为坐标原点，`QConicalGradient` 绕外环方框中心按当前动画角度展开。峰值颜色改用完全不透明的主题色，最后统一乘以卡片相关的 `opacity`。
2. **径向遮罩负责内缘。** 先绘制整个圆盘，外圆边缘由抗锯齿决定。再用 `CompositionMode_DestinationIn` 将圆盘的像素 alpha 乘以遮罩的 alpha。外半径记为 `R`，`R−3.5px` 内侧完全透明，接着在 `1px` 内逐渐变为不透明，外侧由圆盘本身的边界裁掉。这就是图中薄弧向内变柔的来源。
3. **遮罩操作留在离屏图中。** `DestinationIn` 只作用于透明的 `ringLayer`，随后再把该层叠回控件。`qCeil(diameter * dpr)` 分配物理像素，`setDevicePixelRatio(dpr)` 让路径、半径和羽化宽度以逻辑像素工作。录制版每次重绘都会生成这个小环图层，径向遮罩尚未单独缓存。

### 7.5 投影沿圆角主体向下偏移

```cpp
QImage renderBodyShadow(const QSize& size, const QRectF& body, QColor color, qreal dpr){
    const QSize pixelSize(qCeil(size.width() * dpr), qCeil(size.height() * dpr));
    QImage mask(pixelSize, QImage::Format_ARGB32_Premultiplied);
    mask.fill(Qt::transparent);

    const qreal unit = body.width() / (RingSize - 1.0 - 2.0 * BodyInset);
    const qreal shrink = 8.0 * unit;
    const QRectF shadowRect = body.adjusted(shrink, shrink, -shrink, -shrink)
                                  .translated(0, 15.0 * unit);
    const qreal radius = shadowRect.width() * CornerRatio;
    QPainterPath outline;
    outline.addRoundedRect(shadowRect, radius, radius, Qt::AbsoluteSize);
    color.setAlpha(128);
    {
        QPainter maskPainter(&mask);
        maskPainter.scale(dpr, dpr);
        maskPainter.setRenderHint(QPainter::Antialiasing);
        maskPainter.fillPath(outline, color);
    }

    // Render the blur in physical pixels, then assign the widget DPR.
    const QRectF pixelRect(mask.rect());
    QGraphicsScene scene(pixelRect);
    auto* item = scene.addPixmap(QPixmap::fromImage(mask));
    auto* blur = new QGraphicsBlurEffect;
    blur->setBlurRadius(17.0 * unit * dpr);
    blur->setBlurHints(QGraphicsBlurEffect::QualityHint);
    item->setGraphicsEffect(blur);

    QImage result(pixelSize, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    {
        QPainter shadowPainter(&result);
        scene.render(&shadowPainter, pixelRect, pixelRect);
    }
    result.setDevicePixelRatio(dpr);
    return result;
}
```

1. **阴影轮廓与主体同类。** 从主体矩形开始，在标称尺寸下每边内缩 `8px`，再向下移 `15px`，用同一个 `CornerRatio = 0.28` 生成较小的圆角路径。这使柔影更集中于主体下方，边缘也能顺着主体形状过渡。
2. **柔化发生在物理像素坐标。** 先把主题色的 alpha 设为 `128`，将圆角轮廓画到透明蒙版。随后用 `QGraphicsScene` 和 `QGraphicsBlurEffect` 柔化，标称半径以 `17px` 逻辑像素为起点，并按缩放比例换算到物理像素。渲染完成后才给结果图设置 DPR，回贴时按控件逻辑坐标对齐。
3. **投影不随外环一起转动。** 环重绘时复用 `_shadowLayer`，只有主体矩形、控件尺寸、主题色或 DPR 改变时才重算。投影同样与原版对照录制，浅底上的宽柔边缘更容易辨认。

### 7.6 绘制顺序和验证范围

`paintEvent()` 中，改动从几何计算开始，到建立主体路径为止。以下是实际函数开头的摘录，后续接用户原来的底色、暗部和高光填充。

```cpp
void ColorOrb::paintEvent(QPaintEvent*){
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal side = qMin(RingSize, qMin(width() - 2 * SidePadding,
                                          height() - 2 * VerticalPadding));
    if (side <= 2 * BodyInset + 1)
        return;

    const QRectF outer((width() - side) * 0.5 + 0.5,
                       (height() - side) * 0.5 + 0.5,
                       side - 1.0, side - 1.0);
    const QRectF orbRect = outer.adjusted(BodyInset, BodyInset, -BodyInset, -BodyInset);
    const qreal dpr = devicePixelRatioF();
    const QWidget* panel = parentWidget() ? parentWidget() : this;
    const QColor background = panel->palette().color(panel->backgroundRole());
    paintSoftRing(p, outer, _color, _ringAngle, ringOpacity(_color, background), dpr);

    if (_shadowLayer.isNull() || _shadowRect != orbRect || _shadowSize != size()
        || _shadowColor != _color || !qFuzzyCompare(_shadowDpr, dpr)){
        _shadowLayer = renderBodyShadow(size(), orbRect, _color, dpr);
        _shadowRect = orbRect;
        _shadowSize = size();
        _shadowColor = _color;
        _shadowDpr = dpr;
    }
    p.drawImage(QPointF(), _shadowLayer);

    QPainterPath bodyPath;
    const qreal cornerRadius = orbRect.width() * CornerRatio;
    bodyPath.addRoundedRect(orbRect, cornerRadius, cornerRadius, Qt::AbsoluteSize);
```

绘制顺序为**外环 → 静态投影 → 圆角主体及内部光影**。主体仍是原有的 `0.28` 圆角。主体两处渐变、停止点及填充语句与原版逐字核对一致。完整客户端已编译并链接。Qt 离屏程序加载了真实 `ColorPage`，并在 `150%` 缩放下记录浅暗底板上的原版与预览版，输出 84 帧、7 秒一圈的 GIF。此次追加仅记录实现，未改动工作区客户端源码。
