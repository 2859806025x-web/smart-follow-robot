# 智能跟随搬运机器人 · 三维模型索取清单

> 用途：把「页面上还是几何体」的部件逐个换成真实模型。
> 分类：**A 公开可直接下载** / **B 需注册登录** / **C 只能向供应商索取** / **D 只能自建**
> 拿到文件后统一要求：单位 mm、Z 轴朝上、装配原点在零件底面中心、格式 STEP（AP214）或 STL。

## 一、按件清单

| # | 部件 | 页面 ID | 建议型号 / 规格 | 来源 | 类别 | 需要的文件 |
|---|---|---|---|---|---|---|
| 1 | 2D 激光雷达 | 68 | SLAMTEC RPLIDAR S2 / S2E | slamtec.com 产品页 → 下载 → 3D Drawing；官方 Wiki「2.1 Datasheet & Usermanual & 3D Drawing」 | B（需登录） | STEP 整机（含旋转头、底座） |
| 2 | 深度相机 | 69 | Intel RealSense D405 | github.com/IntelRealSense/realsense-ros → realsense2_description/meshes | A（已接入） | STL ✅ |
| 3 | 急停按钮 | 62/106/107 | 施耐德 XB4BS844（φ22，40 mm 蘑菇头，1NC） | se.com 产品页「CAD 文档」；traceparts.cn 搜 XB4BS844 | B（TraceParts 需注册） | STEP：按钮头 + 触点底座 + 面板开孔图 |
| 4 | UWB 基站 | 70/71 | Decawave DW3000 模块（如 Qorvo DWM3000EVB / 蓝策 UWB 模组） | 模块厂 FAE 索取；Qorvo 官网只有封装 | C | STEP 或 3D PDF + 天线净空区尺寸 |
| 5 | 轮毂电机 | 30–41 | 8 寸 / 6.5 寸 48V 400W 轮毂电机（含 4096 线编码器） | 电机厂（全顺、中菱、金宇等）索取；GrabCAD 社区模型仅供外形参考 | C | STEP 整轮（轮胎+轮毂+出线），或安装接口图 |
| 6 | 电机驱动器 | 58/59 | 48V 30A 双通道 FOC（ZLTECH / 雷赛 / 峰岹方案） | 驱动器厂官网「下载中心 → 3D」 | B | STEP + 端子位置图 |
| 7 | 主控板 | 57 | RK3568 + STM32H7 载板（自研） | — | D | 自建：板框 DXF + 主要器件高度 |
| 8 | 动力电池包 | 50 | 48V 20Ah 磷酸铁锂 16S（钢壳 180×170×210） | PACK 厂索取外形图；电芯厂给电芯尺寸 | C | STEP 外壳 + 端子/提手位置；内部可简化 |
| 9 | BMS | 51 | 16S 50A 主动均衡 | BMS 厂官网/FAE | C | STEP + 安装孔位 |
| 10 | 主接触器 | 52 | 施耐德 LC1D09 / 国产 48V 直流接触器 | TraceParts（施耐德/正泰） | B | STEP |
| 11 | 保险丝盒 | 53 | 汽车保险丝盒 6 路 + 螺栓保险 | 淘宝/1688 商家常给 3D；或自建 | C/D | STEP |
| 12 | 充电接口 | 54 | XT60 / 品字插 / 航插 GX16 | TE、Molex、Amphenol 官网；TraceParts | B | STEP |
| 13 | 接线端子排 | 60 | 5.08 mm 插拔式端子（Phoenix MSTBA / 国产等同） | Phoenix Contact 官网「CAD 下载」 | B | STEP |
| 14 | IMU | 61 | 维特智能 WT901 / 瑞芬 | 厂商官网或 FAE | C | STEP（多为 PCB 尺寸图） |
| 15 | 通信模组 | 64/109 | 4G Cat.4（移远 EC200）/ 车际 UWB | 移远官网「CAD」；UWB 找模块厂 | C | STEP + 天线位置 |
| 16 | 超声波 | 72–78 | 防水型 φ16 / φ18（Maxbotix MB1240 或国产） | Maxbotix 官网有 STEP；国产索取 | A/C | STEP |
| 17 | 倾角传感器 | 82 | SCA100T / 维特 | 厂商 | C | STEP |
| 18 | 显示模组 | 65 | 2.4 寸 TFT + 亚克力 | 自建 | D | — |
| 19 | 铝型材 / 型材连接件 | 1/2/3/4/5 | 4040 / 4080 国标 | 米思米、怡合达（注册免费下 STEP） | B | STEP |
| 20 | 标准紧固件 | 84–89 | M5/M6/M8 内六角、沉头 | 米思米、怡合达、TraceParts | B | STEP（批量） |
| 21 | 车架 / 围栏 / 前脸面板 / 电池托盘 | 0/10–29/98/117 | 自研钣金 | — | D | 自建或钣金厂按图返 STEP |

## 二、公开发布、无需登录的库（可直接批量抓）

- **TraceParts**：施耐德、西门子、ABB、TE、Molex 的品牌件，注册后免费下 STEP。
- **米思米（misumi-ec.com）**：标准件最全，注册后可下 STEP / IGES，40+ 格式。
- **怡合达**：FA 零件，官网/第三方站有 STEP。
- **GitHub**：开源机器人项目的 `meshes/` 目录常带官方 STL（RealSense 就是这么来的）。
- **GrabCAD / Thingiverse / Printables**：社区模型，外形可参考，孔位不可信。

## 三、给供应商的索取话术（可直接复制）

> 您好，我们在做一台智能跟随搬运机器人，需要在结构设计里使用贵司产品的三维模型做干涉校核与效果图，麻烦提供以下文件：
> 1. 产品 STEP 模型（AP214，单位 mm）；
> 2. 关键安装尺寸图（孔位、轴径、出线方向）；
> 3. 若有 2D DXF 外形轮廓也请一并提供。
> 我们仅用于内部设计与展示，不对外分发模型文件。

## 四、拿到之后怎么用

1. 把 STEP/STL 放到一个目录，告诉我文件名与对应部件；
2. 我用 cascadio 把 STEP 转 GLB、STL 直接读，按包围盒归一化后替换对应 `mkXxx()`；
3. 页面仍然零外部依赖（模型 base64 内嵌），离线双击可开。

> 本机已装好 STEP→GLB 转换（cascadio 0.1.1），STEP 不再是障碍。