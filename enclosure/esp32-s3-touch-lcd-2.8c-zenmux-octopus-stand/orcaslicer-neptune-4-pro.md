# ELEGOO Neptune 4 Pro · 章鱼支架 OrcaSlicer 切片指南

用 OrcaSlicer 2.5.4 选择“打开项目”，加载 [粉色 PETG 整件工程](ZenMux-2.8C-PETG.3mf)。选择加载完整工程，保留工程中的工艺和耗材设置。需要试线时可单独打开[卡位试件工程](clip-test-PETG.3mf)。

1. 在“准备”页核对全局层高 **0.16 mm**、首层 **0.20 mm**。基础预设名称可能仍显示 `0.20mm Standard`，实际层高以“质量”页的数值为准。
2. 在“支撑”页确认已勾选“启用支撑”，类型为 **Tree (auto)**，样式为 **Tree Slim**，仅从打印板生成。
3. 点击“切片单盘”，在“预览”中按线型显示“支撑”和“支撑接触层”。自动树枝在切片后生成。若支撑用料为零，重新用“打开项目”加载 3MF，检查上面两项。

## 本机试切结果

采用 Neptune 4 Pro 0.4 mm 机型和 Standard 工艺，基于 `Elegoo PETG @EN4 Series` 修改。层高 0.16 mm，直线填充 25%，Tree Slim，自动 Brim，独立支撑层高，预设密度 1.25 g/cm³。以下为试切估算。用系统预设重新加载 3MF 后再次切片，生成的打印指令与直接切片一致。整件待实物验证。

| 工程 | 总耗材 | 其中支撑 | 预计耗时 |
| --- | ---: | ---: | ---: |
| [整件](ZenMux-2.8C-PETG.3mf) | 145.3 g | 19.7 g | 9 小时 17 分 |
| [卡位试件](clip-test-PETG.3mf) | 7.3 g | 0.06 g | 29 分 |

核对纹理 PEI 板和首层热床 **80 °C**。本次检查了起始指令 `M190 S80`、`M109 S250` 和后续 `M104 S245`。若本机使用其他类型的打印板，请复查对应温度。Release 中的 [旧版 G-code](https://github.com/gnawux/ZenGadget/releases/download/media-v1/stand-neptune-4-pro-orcaslicer.zip) 仅适用于旧版短槽支架。

下图由整件的试切路径生成，左为正面，右为背面。珊瑚色为模型，青绿色为支撑，深蓝色为接触层。

![Neptune 4 Pro 的 OrcaSlicer Tree Slim 支撑路径](orcaslicer-support-preview.png)

## 从 STL 手动配置

1. 在打印机选择器中添加 ELEGOO，选择 `Elegoo Neptune 4 Pro 0.4 nozzle`。先核对机器上实际安装的喷嘴直径。
2. 在“准备”（Prepare）页选择工艺 `0.20mm Standard @Elegoo N4Pro 0.4 nozzle`，另存为用户预设，方便复用。使用该机型的 Klipper 配置、起止 G-code。
3. 选择 1.75 mm PETG，参照[粉色 PETG 参数表](README.md#粉色-petg)设置温度、冷却、速度和回抽。首层填充 35 mm/s，内部实心填充 80 mm/s，顶面 50 mm/s，支撑 75 mm/s，接触层 45 mm/s，桥接 30 mm/s。
4. 导入 [stand.stl](stand.stl)，按毫米、100% 比例居中摆放。六脚贴平台、圆环朝上，宽 × 深 × 高应约为 **145.28 × 107.88 × 187.10 mm**。

## 工艺参数

在“全局”（Global）工艺设置中开启“高级”（Advanced），可用括号内的英文名称查找。先选支撑类型和样式，再调整树枝参数。

| 分组 | 设置 | 建议初值 |
| --- | --- | --- |
| 质量 | 层高 / 首层层高（Layer height / First layer height） | 0.16 / 0.20 mm |
| 强度 | 墙层数（Wall loops） | 3 |
| 强度 | 顶部 / 底部壳体层数（Top / Bottom shell layers） | 各 5 层，最小厚度分别为 1.0 / 0.8 mm |
| 强度 | 稀疏填充密度 / 图案（Sparse infill density / pattern） | 25% / Rectilinear |
| 支撑 | 启用支撑（Enable support） | 开启 |
| 支撑 | 类型 / 样式（Type / Style） | Tree (auto) / Tree Slim |
| 支撑 | 仅在打印板上（On build plate only） | 开启 |
| 支撑 | 阈值角度（Threshold angle） | **40°** |
| 支撑 | 仅支撑关键区域（Support critical regions only） | 关闭，检查两臂弯折处和圆环内顶 |
| 支撑 | 忽略小悬垂（Ignore small overhangs） | 首次关闭，便于检查眼缘和脚尖 |
| 支撑 | 顶部 Z 间距（Top Z distance） | 0.25 mm |
| 支撑 | 支撑与模型 XY 间距（Support/object XY distance） | 0.60 mm，重点检查导线槽 |
| 支撑 | 顶部接触面层数（Top interface layers） | 3 |
| 支撑 | 顶部接触面间距（Top interface spacing） | 0.30 mm |
| 树状支撑 | 树枝角（Tree support branch angle） | 40° |

**从 Cura 换到 OrcaSlicer 时，先换算悬垂角。** Cura 从竖直方向量起，OrcaSlicer 从水平面量起，因此 Cura 的 50° 约对应这里的 40°。在 OrcaSlicer 中调高阈值会让更多斜面获得支撑。树枝角控制枝条倾斜程度，单独设置。顶部接触面间距指相邻挤出线之间的空隙，数值越小，接触面越密。

## 逐层验看支撑

点击“切片单盘”（Slice plate），在“预览”（Preview）中选择“线型”（Line Type），用右侧层滑块从下往上检查。下表按 Tree Slim 试切中的模型与支撑路径高度定位。独立支撑层高开启时，按 Z 高度查找。

| 离平台高度 | 观察重点 | 需要调整时 |
| --- | --- | --- |
| 首层至 8 mm | 六块脚底都接触平台，树根有足够的落脚面积。 | 若脚尖易翘，可在“其他”中选 Outer brim only，宽度先试 5 mm。 |
| 8–40 mm | 从后脚到右臂依次检查三个卡位及宽口。 | 若树枝进入卡位，局部涂抹阻挡支撑并复查接触面。 |
| 约 40–41 mm | 检查两只眼睛下缘的首圈凸起和浅槽。 | 若眼缘悬空，用“支撑绘制”（Support painting）在下缘局部强制支撑。 |
| 66–92 mm | 检查插头前方的遮挡面、右臂与贴合弧下端。 | 支撑应能从背后剪开取出，清理时避开平整的贴胶面。 |
| 131–145 mm | 查看贴合弧左端及右侧卷尖，尤其是约 140 mm 高的尖端下方。 | 若尖端第一层悬空，局部绘制强制支撑。 |
| 157–162 mm | 检查弧顶合拢前的悬垂。 | 若出现长距离悬空挤出，在内顶绘制强制支撑。 |
| 181–187 mm | 最高的卷尖向回弯，下方有细树枝。 | 同时显示支撑和接触层，确认卷尖底部有承托。 |

每次修改后重新切片。确认预览中的支撑能从圆环开口或两侧分段取出，再按当前打印机预设导出 G-code。用料和时间以本盘预览为准。

## 拆除与试装

待平台冷却后取件，先托住圆环，分段剪开长树枝，再剥离内顶接触层。两个小卷尖要用手托住根部，剪断下方支撑后分段剥离，避免扭断细端。用尖嘴钳轻轻取下眼缘和脚底的小支撑。清理贴合弧和导线槽，保留背胶离型纸试装，检查六脚是否平稳、排线是否受压、USB-C 插头是否能顺利插拔。按[粘贴方向](README.md#粘贴方向)对准背面标记。

## 预设与参数来源

- [OrcaSlicer v2.5.4 的 Neptune 4 Pro 0.4 mm 机型配置](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/resources/profiles/Elegoo/machine/EN4SERIES/Elegoo%20Neptune%204%20Pro%200.4%20nozzle.json)
- [0.20 mm Standard 工艺预设](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/resources/profiles/Elegoo/process/EN4SERIES/0.20mm%20Standard%20%40Elegoo%20N4Pro%200.4%20nozzle.json)
- [支撑阈值、接触面间距和树枝角定义](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/src/libslic3r/PrintConfig.cpp)
