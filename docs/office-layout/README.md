# 嵌入式方案公司 2D 办公区布局

示意平面，供内部讨论用，不是施工图。适用一层约 **400–800 m²**、**30–80 人** 的嵌入式方案公司（软件 + 硬件，不是 SMT 工厂）。

| 文件 | 说明 |
| --- | --- |
| [floor-plan.svg](floor-plan.svg) | 矩形一层 2D 平面图（推荐打开） |
| [floor-plan.png](floor-plan.png) | 同一张图的位图预览 |
| [cruciform.md](cruciform.md) | 十字形办公区网上案例与用法 |
| [cruciform-floor-plan.svg](cruciform-floor-plan.svg) | 十字四翼示意平面 |
| [cruciform-floor-plan.png](cruciform-floor-plan.png) | 十字平面预览 |
| [embedded-office-2d-floor-plan.png](embedded-office-2d-floor-plan.png) | 矩形方案效果示意 |
| [generate_floor_plan.py](generate_floor_plan.py) | 生成矩形平面 |
| [generate_cruciform.py](generate_cruciform.py) | 生成十字平面 |

核心原则：**静（软件办公）→ 半静（调试实验室）→ 脏/热（焊接室）** 单向隔离。样品从仓库进，样机从实验室出。客户参观止于前台、展厅、会议室，不进焊接室。

若场地是十字形标准层（中心核 + 四翼），见 [cruciform.md](cruciform.md)：北翼对外、西翼软件、东翼硬件、南翼实验室/焊接，中心只放 Hub。

## 平面怎么读

示意尺寸 **36 m × 20 m（约 720 m²）**，北向上、入口在北侧：

```
北  入口 / 前台 / 展厅 / 会议室 / 经理室 / 茶歇 / 卫生间
    环形走廊 1.6 m
    软件固件工位（临西窗）  |  硬件工位（靠近实验室）
    玻璃隔断 + 门禁
    调试实验室（ESD） | 老化 | 元器件仓 | 屏蔽小室
    焊接室：手工焊 | 返修 BGA | 清洗 | 锡膏钢网 | 危化品 / 排烟
南
```

动线：

- **访客（红）**：主入口 → 前台 → 样机展厅 → 环形走廊 → 会议室。不进入实验室和焊接室。
- **工程师（蓝）**：硬件工位 → 门禁 → 调试台 → 焊接室 → 回到实验室验证。
- **物料（绿）**：元器件仓 → 焊接室 / 调试台。

## 面积配比

纯实验室项目常见约 60% 实验室 : 40% 办公。嵌入式方案公司更常见：

| 分区 | 建议占比 | 本示意图大约 |
| --- | --- | --- |
| 办公（含硬件/软件工位） | 50–60% | 42% |
| 实验室 + 焊接 | 30–40% | 40% |
| 会议 / 前台 / 走廊 | 10–15% | 18% |

本图把实验室和焊接画得略大，方便硬件打样；软件人数更多时可把办公区向南扩、压缩焊接进深。

## 三个功能区

### 1. 办公区

- 工位临窗；会议室、打印、茶歇沿北侧对外带布置，形成动静分离。
- 硬件工程师靠实验室门，减少抱板走长廊。
- 工位用 4 人组团 + 协作桌，不要用实体墙切断工位带。
- 主通道 1.5–1.8 m，工位间过道约 1.2 m。
- 软件 / 固件约 16 座，硬件约 12 座，可按编制加减组团。

### 2. 焊接室（必须独立成间）

不要和开敞办公混用：焊烟、气味、噪声、热都会干扰软件同事。

- 每台焊台：ESD 台面、腕带接地、局部排烟（桌面吸烟仪或天花吸气臂）。
- 台面下耐热板固定烙铁座；上方任务灯；背后磁吸板挂图纸。
- 分区：手工焊 / 热风返修 / 助焊剂清洗 / 锡膏钢网 / 危化品柜（酒精、助焊剂）。
- 地面防静电地坪；进门腕带测试仪，导电鞋或鞋套。
- 小批量贴片时，锡膏冰箱、搅拌、钢网柜单独一角，不和手工焊抢台面。

### 3. 实验室（调试 / 测试）

- 分区：调试（示波器 + 电源 + 负载）、老化、仓储、可选 RF 屏蔽小室。
- ESD 工作台、防静电椅、模块化抽屉柜；过道 ≥ 1.5 m，方便推车和仪器进出。
- 电源从台面上部走线，避免满地线。
- 射频 / 电机类项目进屏蔽小室，远离开关电源和焊台。
- 焊烟在焊接室处理；实验室只需普通新风和仪器散热。
- 可调无影 LED，减少 PCB 焊盘反光。

## 真实案例里怎么分区

| 公司 | 面积 / 类型 | 平面要点 |
| --- | --- | --- |
| [信步科技福田办公](http://www.archina.com/index.php?a=show&g=works&id=158150&m=index) | 办公 + 测试产线 + 实验室 | 西侧办公、东侧测试/实验室；环形走廊串联会议和茶歇；散热实验室用透明隔断 |
| [Analog Devices 罗利](https://cplteam.com/work/analog-devices-raleigh-dillon-upfit/) | 26,000 sq ft | 开敞工位 + 电子实验室贴外墙采光；封闭会议室居中；设计、焊接、调试在同一层来回 |
| [Renesas 班加罗尔 R&D](https://www.spacematrix.com/en/our-work/case-study/renesas-bangalore) | 120,000 sq ft | 上半区高性能实验室（声学 / 热 / 电磁）；客户展厅与实验室双入口隔离 |
| [新思科技武汉总部](https://lingganlb.com/index/index/detail.html?code=A7539745759413202990) | 14,000 m² | 工位临窗；会议 / 打印 / 咖啡绕核心筒；工位约 2 m × 2 m、1.1 m 高隔断 |
| [NXP 埃因霍温总部](https://www.veldhoencompany.com/cases/nxp-eindhoven) | 12,500 m² | 按 research / corporate / digital 三种工型分区；中庭做展厅 + town hall；研发与行政共用活动办公，但实验室仍独立 |
| [英飞凌上海张江办公](https://competition.adesignaward.com/design.php?ID=180418) | 1,246 m² | R&D 楼层 + 一层门厅；模块化家具、多种会议角；适合对照中小研发层平面 |
| [英飞凌 Warstein 42 号楼](https://www.hpp.com/en/news/ground-breaking-ceremony-for-office-and-laboratory-building-42-infineon-warstein/) | 约 12,400 m² | 一层门厅/展厅，低层餐饮，三层以上灵活办公，实验室与办公楼用主走廊相连 |
| [大疆天空之城](https://www.archdaily.cn/cn/989550/da-jiang-tian-kong-zhi-cheng-fu-si-te-jian-zhu-shi-wu-suo) | 约 24 万 m² | 无柱玻璃体块办公；顶部单独做 4 层通高试飞实验室，测试空间与日常办公竖向隔离 |
| [正芯半导体广州总部](https://aiida-award.com/project/the-headquarters-of-zen-semiconductor-corporation/) | 芯片 R&D | 每层互动区与办公区相邻但拉开距离；参观动线与深研工位分开 |
| [SparkFun 总部](https://news.sparkfun.com/1578) | 80,000 sq ft | 楼上设计/教室，楼下生产：手工装配 → 贴片/回流 → 测试柜 → 库房发货；参观可看产线但不打断工程师工位 |
| 电子装配 / SMT 通用做法 | 生产型 | 原料仓 → SMT/焊接 → ICT/FCT → 维修 → 成品；独立排烟；约 23±3°C、RH 50%±10% |

本示意图骨架来自信步科技：**办公在一侧、实验室/测试在另一侧、环形动线把会议和休息嵌在节点上**；再按嵌入式打样习惯，把焊接室独立做到最南侧。

更小的嵌入式团队也可以对照高校电子工坊：调试工位和焊接室拆开，比混在一张桌上更接近公司做法。

| 场所 | 规模 | 可借鉴点 |
| --- | --- | --- |
| [Aalto Vilhon Paja](https://vilhonpaja.aalto.fi/en/facilities) | 30 个调试工位 + 6 个 ESD 焊台 | 主实验室每人电脑 + 电源 + 万用表；Circuit Shop 单独成间做焊接/SMD/显微镜 |
| [Georgia Tech Van Leer IDC](https://ece.gatech.edu/news/2023/12/georgia-tech-opens-newest-student-makerspace) | 三层电子 makerspace | 一层机加，二层焊台与台式仪器，三层电脑与嵌入式；按楼层把脏、热、静拆开 |
| [Auburn 电子工作台](https://libguides.auburn.edu/c.php?g=1060738&p=11380397) | 两张全套电子台 | 面包板验证 → 焊到 PCB 的流程写进工位配置，适合方案公司打样台 |
| [RIT SHED Electronics](https://docs.make.rit.edu/Textiles%20%26%20Electronics/) | 纺织 + 电子合用层 | 示波器、热风、烙铁、电源集中在 Electronics Bench，元件库就近共享 |

## 深化时还要核对

- 实际轴网、柱距、层高、疏散宽度和防火分区。
- 焊接排烟是否能接到屋面；危化品柜是否满足当地消防。
- ESD 接地与建筑接地的汇接点。
- 实验室配电容量、UPS、是否需要电磁屏蔽。
- 是否上 SMT 小线（上板、印刷、贴片、回流、AOI），上线后焊接区要再加大并做温湿度控制。

## 工位、通道、排烟速查

深化平面时可直接套这些常用尺寸，不必从零猜。

| 项目 | 常用取值 | 来源 |
| --- | --- | --- |
| 实验室模块 | 宽约 10 ft 6 in（3.2 m），进深 20–30 ft；两排 2 ft 6 in 台面 + 5 ft 过道 | [WBDG Research Laboratory](https://legacy.wbdg.org/building-types/research-facilities/research-laboratory) |
| 实验室过道 | ≥ 1.5 m（5 ft），可背对背作业、推车通过 | WBDG / [NIH Lab Module](https://orf.od.nih.gov/TechnicalResources/Documents/Technical%20Bulletins/13TB/Lab%20Module%20Design%20Considerations%20December%202013%20Bulletin_508.pdf) |
| ESD 台面 | 1200 / 1500 / 1800 × 750 mm；研发常用 1800 × 1000 mm | [Detall ESD 工位指南](https://detall-esd.com/esd-workbench/)；[新加坡电子厂定制台](https://esdfurniture.com/portfolio/custom-esd-table-project-for-electronics-manufacturing-in-singapore/) |
| 双手主操作区 | 距身体 30–40 cm 弧内放烙铁、元件、显微镜 | Detall |
| 排烟罩口 | 距焊点 5–10 cm（2–4 in）；吸气臂优先吊顶，少占台面 | [Labs USA 防静电排烟](https://labs-usa.com/blog/static-safe-fume-extractor-electronics/) |
| 焊台排烟量 | 轻量手工焊约 30–65 CFM；组装线 65–140 CFM | Labs USA / Nederman FX 系列 |
| 办公工位 | 约 2 m × 2 m，隔断高约 1.1 m | 新思武汉 |
| EPA 静电电位 | 一级 ≤100 V，二级 ≤200 V，三级 ≤1000 V | [GB 50611-2010](https://www.gcs66.com/document_detail/55508.html) |
| 接地干线 | 截面 ≥95 mm²；接点电阻 ≤0.1 Ω；腕带/台垫禁止串联接地 | GB 50611 / [EPA 构建说明](https://siyan.tech/index.php?c=show&id=195) |

焊接室排烟臂本身也要导电、接地，避免抽风装置变成静电源。办公楼里桌面吸烟仪不如吊顶吸气臂或 Weller Zero Smog 一类集中机。

## 参考

### 十字形办公区

- 案例与用法：[cruciform.md](cruciform.md)
- Stockley Park 十字办公（翼进深 13.5 m，楼梯在翼端）：<https://www.building.co.uk/focus/case-study-1-no-8-the-square-stockley-park/2677.article>
- Arup Journal 1998-3（Stockley Park 平面概念）：<https://www.arup.com/globalassets/downloads/arup-journal/the-arup-journal-1998-issue-3.pdf>
- 伦敦 55 Broadway 十字塔楼：<https://content.tfl.gov.uk/research-guide-8-55-broadway.pdf>
- Place Ville Marie 十字塔 / Sid Lee：<https://metropolismag.com/projects/sid-lee-architecture-montreal-place-ville-marie/>
- Gowling WLG 十字楼板室内（中心 Hub + 三翼）：<https://www.archello.com/project/gowling-wlg-offices>
- 天筠工业办公组团（模块拼 I/T/L/十字）：<https://lingganlb.com/index/index/detail.html?code=A7517266021138728335>
- 山大地纬软件园（四叶交汇 Hub）：<https://www.archiposition.com/items/20211228111928>
- 超高层核心筒「十」字电梯厅：<https://www.onewedesign.com/xingyezixun/13-611.html>

### 办公 + 实验室案例（平面/分区）

- 信步科技福田：<http://www.archina.com/index.php?a=show&g=works&id=158150&m=index>
- Analog Devices 罗利：<https://cplteam.com/work/analog-devices-raleigh-dillon-upfit/>
- Renesas 班加罗尔：<https://www.spacematrix.com/en/our-work/case-study/renesas-bangalore>
- 新思科技武汉：<https://lingganlb.com/index/index/detail.html?code=A7539745759413202990>
- NXP 埃因霍温：<https://www.veldhoencompany.com/cases/nxp-eindhoven>
- 英飞凌上海张江：<https://competition.adesignaward.com/design.php?ID=180418>
- 英飞凌 Warstein 办公实验楼：<https://www.hpp.com/en/news/ground-breaking-ceremony-for-office-and-laboratory-building-42-infineon-warstein/>
- 大疆天空之城：<https://www.archdaily.cn/cn/989550/da-jiang-tian-kong-zhi-cheng-fu-si-te-jian-zhu-shi-wu-suo>
- 正芯半导体广州总部：<https://aiida-award.com/project/the-headquarters-of-zen-semiconductor-corporation/>
- SparkFun 新总部（8 万 sq ft，设计楼上 / 产线楼下）：<https://news.sparkfun.com/1578>
- SparkFun 参观动线（手工装配、贴片、测试柜、库房）：<http://www.neufeld.newton.ks.us/electronics/?p=624>
- NVIDIA GPU 测试实验室隔声控制室：<https://allnoisecontrol.com/wp-content/uploads/2025/12/NVIDIA-%E2%80%94-High-STC-Modular-Command-Centers-for-AI-GPU-Testing-Labs.pdf>
- 德州仪器产线设备隔声罩（测试区降噪）：<https://allnoisecontrol.com/wp-content/uploads/2025/12/Case-Study-3-METAL-ENCLOSURES.pdf>

### 高校 / 工坊（小团队最容易抄）

- Aalto Vilhon Paja（30 调试位 + 独立 Circuit Shop）：<https://vilhonpaja.aalto.fi/en/facilities>
- Georgia Tech Van Leer 电子 makerspace：<https://ece.gatech.edu/news/2023/12/georgia-tech-opens-newest-student-makerspace>
- Auburn 电子工作台配置与打样流程：<https://libguides.auburn.edu/c.php?g=1060738&p=11380397>
- RIT SHED 电子台设备清单：<https://docs.make.rit.edu/Textiles%20%26%20Electronics/>

### 实验室平面、焊台、ESD 家具

- OnePointe 电子实验室分区：<https://www.onepointesolutions.com/blog/designing-an-electronics-laboratory/>
- Labs USA 实验室平面步骤：<https://labs-usa.com/blog/laboratory-floor-plan/>
- Pandect 电子车间焊台与排烟改造：<https://klicktechnology.co.uk/electronics-workshop-refurbishment/>
- 嵌入式 ESD 工位：<https://messungworkplacetechnology.com/blogs/industrial-workstations/designing-workspaces-for-embedded-systems-a-guide-to-ergonomic-esd-safe-and-modular-infrastructure/>
- Messung 电子制造工位：<https://messungworkplacetechnology.com/blogs/esd-workstations/how-to-design-an-efficient-electronics-manufacturing-workstation-for-maximum-productivity/>
- Detall ESD 工作台（尺寸、接地母排、伸手范围）：<https://detall-esd.com/esd-workbench/>
- 荷兰双面 ESD 装配台案例：<https://esdfurniture.com/portfolio/netherlands-project-double-sided-esd-workstations-for-electronics-assembly/>
- 新加坡 1800×1000 ESD 集成台：<https://esdfurniture.com/portfolio/custom-esd-table-project-for-electronics-manufacturing-in-singapore/>
- Altium 从零配电子实验室：<https://resources.altium.com/p/kitting-out-electronics-lab-scratch>
- Labs USA 防静电焊烟臂：<https://labs-usa.com/blog/static-safe-fume-extractor-electronics/>
- SICOLAB 电子研发实验室装修（研发 / 测试 / 组装 / 办公）：<http://sicolab.com/laboratoryfitoutsolutions/info_itemid_588_lcid_1.html>
- WBDG 实验室模块与天花服务桥架：<https://legacy.wbdg.org/building-types/research-facilities/research-laboratory>
- NIH 实验室模块宽度：<https://orf.od.nih.gov/TechnicalResources/Documents/Technical%20Bulletins/13TB/Lab%20Module%20Design%20Considerations%20December%202013%20Bulletin_508.pdf>
- 马里兰大学实验室设计指南（吸气臂面风速、位置）：<https://essr.umd.edu/sites/default/files/2025-05/UMD_LaboratoryDesignGuide.pdf>

### 规范与 EPA

- GB 50611-2010 电子工程防静电设计规范：<https://www.gcs66.com/document_detail/55508.html>
- 防静电工作区 EPA 构建（对照 ANSI/ESD S20.20、IEC 61340-5-1）：<https://siyan.tech/index.php?c=show&id=195>
- Rtwork 焊台组成（ESD 桌 + 椅 + 排烟）：<https://rtwork-esd.com/soldering-station-essential-components/>

重新出图：

```bash
python3 docs/office-layout/generate_floor_plan.py
python3 docs/office-layout/generate_cruciform.py
```
