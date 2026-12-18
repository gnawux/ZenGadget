# ELEGOO Neptune 4 Pro · 章鱼支架 OrcaSlicer 切片指南

建议首次试印采用 **0.2 mm 层高、25% 直线填充、自动有机树状支撑**。以下设置按 OrcaSlicer v2.5.4 的机型、工艺预设和参数定义整理，实际支撑路径、用料和打印时间待 OrcaSlicer 试切确认。

## 选择预设并摆放模型

1. 在打印机选择器中添加 ELEGOO，选择 `Elegoo Neptune 4 Pro 0.4 nozzle`。先核对机器上实际安装的喷嘴直径。
2. 在“准备”（Prepare）页选择工艺 `0.20mm Standard @Elegoo N4Pro 0.4 nozzle`，另存为用户预设，方便复用。使用该机型的 Klipper 配置、起止 G-code 和回抽设置。
3. 选择与实际 1.75 mm PLA+ 匹配的耗材预设。喷嘴温度、热床温度、冷却和最大体积流量按线材建议及本机校准结果设置。
4. 导入 [stand.stl](stand.stl)，按毫米、100% 比例居中摆放。六脚贴平台、圆环朝上，宽 × 深 × 高应约为 **123.56 × 107.88 × 167.77 mm**。

## 工艺参数

在“全局”（Global）工艺设置中开启“高级”（Advanced），可用括号内的英文名称查找。先选支撑类型和样式，再调整树枝参数。

| 分组 | 设置 | 建议初值 |
| --- | --- | --- |
| 质量 | 层高 / 首层层高（Layer height / First layer height） | 0.20 / 0.20 mm |
| 强度 | 墙层数（Wall loops） | 3 |
| 强度 | 顶部 / 底部壳体层数（Top / Bottom shell layers） | 各 5 层，按 0.20 mm 层高约为 1 mm |
| 强度 | 稀疏填充密度 / 图案（Sparse infill density / pattern） | 25% / Rectilinear |
| 支撑 | 启用支撑（Enable support） | 开启 |
| 支撑 | 类型 / 样式（Type / Style） | Tree (auto) / Organic |
| 支撑 | 仅在打印板上（On build plate only） | 开启 |
| 支撑 | 阈值角度（Threshold angle） | **40°** |
| 支撑 | 仅支撑关键区域（Support critical regions only） | 关闭，检查两臂弯折处和圆环内顶 |
| 支撑 | 忽略小悬垂（Ignore small overhangs） | 首次关闭，便于检查眼缘和脚尖 |
| 支撑 | 顶部 Z 间距（Top Z distance） | 0.20 mm |
| 支撑 | 支撑与模型 XY 间距（Support/object XY distance） | 0.60 mm，重点检查导线槽 |
| 支撑 | 顶部接触面层数（Top interface layers） | 3 |
| 支撑 | 顶部接触面间距（Top interface spacing） | 0.20 mm |
| 树状支撑 | 树枝最大角 / 首选角（Tree support branch angle / Preferred Branch Angle） | 40° / 25° |

**从 Cura 换到 OrcaSlicer 时，先换算悬垂角。** Cura 从竖直方向量起，OrcaSlicer 从水平面量起，因此 Cura 的 50° 约对应这里的 40°。在 OrcaSlicer 中调高阈值会让更多斜面获得支撑。树枝角控制枝条倾斜程度，单独设置。顶部接触面间距指相邻挤出线之间的空隙，数值越小，接触面越密。

## 逐层验看支撑

点击“切片单盘”（Slice plate），在“预览”（Preview）中选择“线型”（Line Type），用右侧层滑块从下往上检查。下表是按模型几何和 Cura 试切结果选取的检查高度。可对照 [Cura 支撑参考图](support-preview.png) 定位部位，OrcaSlicer 会自行生成树枝路径。

| 离平台高度 | 观察重点 | 需要调整时 |
| --- | --- | --- |
| 首层至 19 mm | 六块脚底都接触平台，树根有足够的落脚面积。 | 若脚尖易翘，可在“其他”中选 Outer brim only，宽度先试 5 mm。 |
| 40–42 mm | 检查两只眼睛下缘的首圈凸起和浅槽。 | 若眼缘悬空，用“支撑绘制”（Support painting）在下缘局部强制支撑。 |
| 93–112 mm | 检查举起的触手与贴合弧交界处。转到背面，沿右臂查看整条导线槽。 | 若树枝深入槽内，局部涂抹阻挡支撑，重切后确认弯折处仍有承托。 |
| 148–160 mm | 检查圆环内顶合拢前的路径，尤其是左右两边向中间延伸的悬垂。 | 若弧顶出现长距离悬空挤出，先在内顶绘制强制支撑。若树枝受限，再取消“仅在打印板上”，检查头顶新增的接触点。 |

每次修改后重新切片。确认预览中的支撑能从圆环开口或两侧分段取出，再按当前打印机预设导出 G-code。用料和时间以本盘预览为准。

## 拆除与试装

待平台冷却后取件，先托住圆环，分段剪开长树枝，再剥离内顶接触层。用尖嘴钳轻轻取下眼缘和脚底的小支撑。清理贴合弧和导线槽，保留背胶离型纸试装，检查六脚是否平稳、排线是否受压、USB-C 插头是否能顺利插拔。

## 预设与参数来源

- [OrcaSlicer v2.5.4 的 Neptune 4 Pro 0.4 mm 机型配置](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/resources/profiles/Elegoo/machine/EN4SERIES/Elegoo%20Neptune%204%20Pro%200.4%20nozzle.json)
- [0.20 mm Standard 工艺预设](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/resources/profiles/Elegoo/process/EN4SERIES/0.20mm%20Standard%20%40Elegoo%20N4Pro%200.4%20nozzle.json)
- [支撑阈值、接触面间距和树枝角定义](https://github.com/OrcaSlicer/OrcaSlicer/blob/v2.5.4/src/libslic3r/PrintConfig.cpp)
