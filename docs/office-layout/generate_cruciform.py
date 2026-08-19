#!/usr/bin/env python3
"""Generate a schematic cruciform (plus-shaped) office floor plan."""

from pathlib import Path

OX, OY = 70, 70
SCALE = 16
CANVAS_W, CANVAS_H = 1280, 920


def m(x, y):
    return OX + x * SCALE, OY + y * SCALE


def mx(x):
    return OX + x * SCALE


def my(y):
    return OY + y * SCALE


def rect(x, y, w, h, fill, stroke="#2c3e50", sw=1.4):
    px, py = m(x, y)
    return (
        f'<rect x="{px:.1f}" y="{py:.1f}" width="{w * SCALE:.1f}" '
        f'height="{h * SCALE:.1f}" fill="{fill}" stroke="{stroke}" '
        f'stroke-width="{sw}"/>'
    )


def label(x, y, text, size=13, weight="700", fill="#1a1a1a", anchor="middle"):
    px, py = m(x, y)
    return (
        f'<text x="{px:.1f}" y="{py:.1f}" text-anchor="{anchor}" '
        f'font-size="{size}" font-weight="{weight}" fill="{fill}">{text}</text>'
    )


def desk(x, y, w=1.4, h=0.7, fill="#f7fbff"):
    return rect(x, y, w, h, fill, stroke="#5b8db8", sw=0.8)


parts = [
    f'''<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="{CANVAS_W}" height="{CANVAS_H}"
     viewBox="0 0 {CANVAS_W} {CANVAS_H}" font-family="WenQuanYi Micro Hei, Noto Sans CJK SC, sans-serif">
  <defs>
    <marker id="arr-red" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto">
      <path d="M0,0 L8,3 L0,6 Z" fill="#c0392b"/>
    </marker>
    <marker id="arr-blue" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto">
      <path d="M0,0 L8,3 L0,6 Z" fill="#2471a3"/>
    </marker>
  </defs>
  <rect width="100%" height="100%" fill="#fafafa"/>
  <text x="{CANVAS_W/2:.0f}" y="32" text-anchor="middle" font-size="22" font-weight="700">十字形办公区示意平面图</text>
  <text x="{CANVAS_W/2:.0f}" y="54" text-anchor="middle" font-size="12" fill="#555">四翼进深 12 m · 中心 Hub 12 m × 12 m · 约 912 m² · 嵌入式方案公司用法：一翼一功能</text>
'''
]

# Four wings + core
# North 18,0 12x18  public
parts.append(rect(18, 0, 12, 18, "#f3e6c8"))
# West 0,18 18x12  software
parts.append(rect(0, 18, 18, 12, "#d6e8f7"))
# East 30,18 18x12  hardware
parts.append(rect(30, 18, 18, 12, "#c5dcf0"))
# South 18,30 12x18  lab+solder
parts.append(rect(18, 30, 12, 10, "#d4edda"))
parts.append(rect(18, 40, 12, 8, "#f8d7b0"))
# Core
parts.append(rect(18, 18, 12, 12, "#ececec"))

# Outer outline of the cross (path)
cross = (
    f'<path d="M {mx(18):.1f} {my(0):.1f} H {mx(30):.1f} V {my(18):.1f} '
    f'H {mx(48):.1f} V {my(30):.1f} H {mx(30):.1f} V {my(48):.1f} '
    f'H {mx(18):.1f} V {my(30):.1f} H {mx(0):.1f} V {my(18):.1f} '
    f'H {mx(18):.1f} Z" fill="none" stroke="#1a1a1a" stroke-width="3.2"/>'
)
parts.append(cross)

# Inner core
parts.append(rect(18, 18, 12, 12, "none", sw=2.0))
parts.append(
    f'<line x1="{mx(18):.1f}" y1="{my(40):.1f}" x2="{mx(30):.1f}" y2="{my(40):.1f}" stroke="#2c3e50" stroke-width="2"/>'
)

# North public rooms
parts.append(rect(18, 0, 12, 5.5, "none", sw=1.1))
parts.append(label(24, 1.4, "北翼 · 对外"))
parts.append(label(24, 3.2, "前台 / 展厅", size=12, weight="400"))
parts.append(rect(19, 1.8, 3.2, 1.4, "#e8d5a8", stroke="#8a6d3b", sw=0.8))
parts.append(rect(23, 1.8, 6.0, 2.4, "#efe6c8", stroke="#8a6d3b", sw=0.8))
parts.append(rect(18, 5.5, 6, 6.5, "none", sw=1.1))
parts.append(rect(24, 5.5, 6, 6.5, "none", sw=1.1))
parts.append(label(21, 8.6, "大会议室", size=12))
parts.append(label(27, 8.6, "小会议 / 经理", size=12))
parts.append(rect(19.2, 7.0, 3.6, 2.2, "#efe6c8", stroke="#8a6d3b", sw=0.8))
parts.append(rect(25.2, 7.2, 3.4, 2.0, "#efe6c8", stroke="#8a6d3b", sw=0.8))
parts.append(label(24, 13.2, "疏散楼梯在翼端", size=11, fill="#666"))
parts.append(rect(21.5, 14.5, 5, 2.8, "#ddd", sw=1.0))
parts.append(label(24, 16.1, "北翼楼梯", size=11, fill="#555"))

# West software
parts.append(label(9, 19.4, "西翼 · 软件 / 固件（临窗）"))
for cx, cy in ((1.2, 20.4), (5.2, 20.4), (1.2, 24.4), (5.2, 24.4), (9.4, 20.4)):
    parts.append(desk(cx, cy))
    parts.append(desk(cx + 1.55, cy))
    parts.append(desk(cx, cy + 1.15))
    parts.append(desk(cx + 1.55, cy + 1.15))
parts.append(label(9, 28.6, "约 20 座  ·  静区", size=11, fill="#3d5a73"))
parts.append(rect(0.4, 21.5, 0.35, 7, "#a8d4ef", stroke="#2c6c9e", sw=0.8))

# East hardware
parts.append(label(39, 19.4, "东翼 · 硬件工程师"))
for cx, cy in ((31.2, 20.4), (35.2, 20.4), (39.2, 20.4), (31.2, 24.4), (35.2, 24.4)):
    parts.append(desk(cx, cy, fill="#eaf4fb"))
    parts.append(desk(cx + 1.55, cy, fill="#eaf4fb"))
    parts.append(desk(cx, cy + 1.15, fill="#eaf4fb"))
    parts.append(desk(cx + 1.55, cy + 1.15, fill="#eaf4fb"))
parts.append(label(39, 28.6, "约 20 座  ·  靠近南翼实验室", size=11, fill="#3d5a73"))
parts.append(rect(47.25, 21.5, 0.35, 7, "#a8d4ef", stroke="#2c6c9e", sw=0.8))

# Core hub
parts.append(label(24, 19.7, "中心 Hub"))
parts.append(rect(19.2, 20.4, 4.2, 3.2, "#d5d8dc", sw=1.0))
parts.append(label(21.3, 22.2, "电梯", size=11, fill="#555"))
parts.append(rect(24.0, 20.4, 2.6, 3.2, "#d5d8dc", sw=1.0))
parts.append(label(25.3, 22.2, "楼梯", size=11, fill="#555"))
parts.append(rect(27.0, 20.4, 2.4, 3.2, "#d5d8dc", sw=1.0))
parts.append(label(28.2, 22.2, "管井", size=11, fill="#555"))
parts.append(rect(19.2, 24.2, 4.4, 2.6, "#fdebd0", sw=1.0))
parts.append(label(21.4, 25.7, "茶歇", size=11))
parts.append(rect(24.0, 24.2, 5.4, 2.6, "#d6eaf8", sw=1.0))
parts.append(label(26.7, 25.7, "协作 / 打印", size=11))
parts.append(rect(19.2, 27.2, 4.4, 2.2, "#eee", sw=1.0))
parts.append(label(21.4, 28.5, "卫生间", size=11, fill="#555"))
parts.append(rect(24.0, 27.2, 5.4, 2.2, "#ead1dc", sw=1.0))
parts.append(label(26.7, 28.5, "门禁 / 更衣", size=11))

# South lab
parts.append(label(24, 31.3, "南翼前段 · 调试实验室 ESD"))
for bx in (18.6, 21.0, 23.4, 25.8):
    parts.append(rect(bx, 32.2, 2.1, 0.85, "#eaf6ee", stroke="#2d6a4f", sw=0.8))
    parts.append(rect(bx, 35.4, 2.1, 0.85, "#eaf6ee", stroke="#2d6a4f", sw=0.8))
parts.append(rect(18.5, 37.0, 3.4, 2.4, "#fff3cd", stroke="#9a7b0a", sw=0.9))
parts.append(label(20.2, 38.4, "元器件仓", size=11))
parts.append(rect(22.4, 37.0, 3.4, 2.4, "#e2d4f0", stroke="#6c3483", sw=0.9))
parts.append(label(24.1, 38.4, "屏蔽小室", size=11))
parts.append(rect(26.2, 37.0, 3.3, 2.4, "#c8e6c0", stroke="#2d6a4f", sw=0.9))
parts.append(label(27.85, 38.4, "老化", size=11))

# South solder
parts.append(label(24, 41.2, "南翼尽端 · 焊接室（独立排烟）"))
for i, sx in enumerate((18.6, 21.4, 24.2)):
    parts.append(rect(sx, 42.2, 2.4, 2.4, "#fce5cd", stroke="#b86b1c", sw=0.8))
    parts.append(label(sx + 1.2, 43.5, f"焊{i+1}", size=10, weight="400"))
parts.append(rect(27.0, 42.2, 2.4, 2.4, "#fce5cd", stroke="#b86b1c", sw=0.8))
parts.append(label(28.2, 43.5, "BGA", size=10, weight="400"))
parts.append(rect(18.6, 45.0, 3.0, 2.4, "#fce5cd", stroke="#b86b1c", sw=0.8))
parts.append(label(20.1, 46.4, "清洗", size=10, weight="400"))
parts.append(rect(22.0, 45.0, 3.4, 2.4, "#d6eaf8", stroke="#1a5276", sw=0.8))
parts.append(label(23.7, 46.4, "锡膏", size=10, weight="400"))
parts.append(rect(25.8, 45.0, 3.6, 2.4, "#f9e79f", stroke="#b7950b", sw=0.8))
parts.append(label(27.6, 46.4, "危化/排烟", size=10, weight="400"))

# Circulation
def arrow(pts, color, marker):
    d = "M " + " L ".join(f"{m(x,y)[0]:.1f} {m(x,y)[1]:.1f}" for x, y in pts)
    return f'<path d="{d}" fill="none" stroke="{color}" stroke-width="2.2" stroke-dasharray="7 4" marker-end="url(#{marker})"/>'


parts.append(arrow([(24, 0.4), (24, 4.8), (24, 10), (24, 17.2)], "#c0392b", "arr-red"))
parts.append(label(27.6, 4.0, "访客止于北翼", size=11, fill="#c0392b"))
parts.append(arrow([(36, 24), (30.4, 24), (24, 24), (24, 33), (24, 42)], "#2471a3", "arr-blue"))
parts.append(label(32.2, 32.8, "工程师：东翼→实验室→焊接", size=11, fill="#2471a3"))

# North arrow
parts.append(
    f'''<g>
    <polygon points="1180,88 1170,124 1180,116 1190,124" fill="#1a1a1a"/>
    <text x="1180" y="142" text-anchor="middle" font-size="13" font-weight="700">N</text>
  </g>'''
)

# Dimensions
parts.append(
    f'<text x="{mx(24):.1f}" y="{my(-0.9):.1f}" text-anchor="middle" font-size="11">北翼 12 × 18 m</text>'
)
parts.append(
    f'<text x="{mx(-1.2):.1f}" y="{my(24.3):.1f}" text-anchor="end" font-size="11">西翼 18 × 12 m</text>'
)
parts.append(
    f'<text x="{mx(49.2):.1f}" y="{my(24.3):.1f}" font-size="11">东翼 18 × 12 m</text>'
)
parts.append(
    f'<text x="{mx(24):.1f}" y="{my(49.4):.1f}" text-anchor="middle" font-size="11">南翼 12 × 18 m（前 10 m 实验室 + 后 8 m 焊接）</text>'
)

# Legend
lx, ly = 820, 200
parts.append(f'<rect x="{lx}" y="{ly}" width="420" height="520" rx="8" fill="white" stroke="#ccc"/>')
parts.append(f'<text x="{lx+16}" y="{ly+28}" font-size="15" font-weight="700">十字形怎么用</text>')
legend = [
    ("#f3e6c8", "北翼：访客、展厅、会议（对外）"),
    ("#ececec", "中心 Hub：电梯、茶歇、门禁、卫生间"),
    ("#d6e8f7", "西翼：软件 / 固件开敞工位"),
    ("#c5dcf0", "东翼：硬件工位，就近进实验室"),
    ("#d4edda", "南翼前段：调试实验室、仓库、RF"),
    ("#f8d7b0", "南翼尽端：焊接室，翼端排烟井"),
]
for i, (c, t) in enumerate(legend):
    yy = ly + 50 + i * 28
    parts.append(f'<rect x="{lx+16}" y="{yy}" width="22" height="14" fill="{c}" stroke="#555"/>')
    parts.append(f'<text x="{lx+46}" y="{yy+12}" font-size="12">{t}</text>')

notes = [
    "网上常见做法：服务核放十字中心，四翼临窗办公。",
    "Stockley Park：翼进深约 13.5 m，疏散楼梯在翼端。",
    "Place Ville Marie / Gowling：中心做员工 Hub，",
    "各翼按业务组分，角部办公改成协作间。",
    "山大地纬：工作在叶瓣，会议茶歇在交汇 Hub。",
    "天筠组团：8.4 m 网格可拼成 I / T / L / 十字。",
    "嵌入式公司：脏热功能只放一翼尽端，勿四翼混用。",
    "翼进深宜 11–13 m，外墙到核心筒不宜超过 15 m。",
    "四翼交接处容易迷路，要用颜色/地铺做导视。",
]
for i, t in enumerate(notes):
    parts.append(f'<text x="{lx+16}" y="{ly+240 + i*24}" font-size="12" fill="#333">{t}</text>')

parts.append(
    f'<text x="70" y="880" font-size="11" fill="#666">示意平面，非施工图。参考：Arup Stockley Park、I.M. Pei Place Ville Marie、Gowling WLG、55 Broadway、天筠工业办公组团、山大地纬软件园。</text>'
)
parts.append("</svg>\n")

out = Path(__file__).with_name("cruciform-floor-plan.svg")
out.write_text("".join(parts), encoding="utf-8")
print(f"wrote {out}")
