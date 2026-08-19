#!/usr/bin/env python3
"""Generate a schematic 2D floor plan SVG for an embedded-systems company."""

from pathlib import Path

OX, OY = 52, 78
SCALE = 24  # px per meter
W_M, H_M = 36.0, 20.0
BW, BH = W_M * SCALE, H_M * SCALE
CANVAS_W, CANVAS_H = 1340, 820


def m(x: float, y: float) -> tuple[float, float]:
    return OX + x * SCALE, OY + y * SCALE


def mx(x: float) -> float:
    return OX + x * SCALE


def my(y: float) -> float:
    return OY + y * SCALE


def rect(x, y, w, h, fill, stroke="#2c3e50", sw=1.2, extra=""):
    px, py = m(x, y)
    return (
        f'<rect x="{px:.1f}" y="{py:.1f}" width="{w * SCALE:.1f}" '
        f'height="{h * SCALE:.1f}" fill="{fill}" stroke="{stroke}" '
        f'stroke-width="{sw}" {extra}/>'
    )


def label(x, y, text, size=13, weight="700", fill="#1a1a1a", anchor="middle"):
    px, py = m(x, y)
    return (
        f'<text x="{px:.1f}" y="{py:.1f}" text-anchor="{anchor}" '
        f'font-size="{size}" font-weight="{weight}" fill="{fill}">{text}</text>'
    )


def sublabel(x, y, text, size=10, fill="#444", anchor="middle"):
    return label(x, y, text, size=size, weight="400", fill=fill, anchor=anchor)


def desk(x, y, w=1.4, h=0.7, fill="#f7fbff"):
    return rect(x, y, w, h, fill, stroke="#5b8db8", sw=0.9)


def chair(cx, cy, r=0.18, fill="#8aa8c4"):
    px, py = m(cx, cy)
    return f'<circle cx="{px:.1f}" cy="{py:.1f}" r="{r * SCALE:.1f}" fill="{fill}" stroke="#2c3e50" stroke-width="0.7"/>'


def door_gap_h(x, y, width=0.9):
    """Erase a horizontal wall segment by overlaying a white gap, plus swing."""
    px, py = m(x, y)
    gap = (
        f'<rect x="{px:.1f}" y="{py - 1.6:.1f}" width="{width * SCALE:.1f}" '
        f'height="3.2" fill="#f4f4f4" stroke="none"/>'
    )
    # quarter-circle swing into the room (downward)
    r = width * SCALE
    swing = (
        f'<path d="M {px:.1f} {py:.1f} A {r:.1f} {r:.1f} 0 0 1 {px + r:.1f} {py + r:.1f}" '
        f'fill="none" stroke="#666" stroke-width="0.8" stroke-dasharray="2 2"/>'
    )
    leaf = (
        f'<line x1="{px:.1f}" y1="{py:.1f}" x2="{px:.1f}" y2="{py + r:.1f}" '
        f'stroke="#2c3e50" stroke-width="1.4"/>'
    )
    return gap + swing + leaf


def door_gap_v(x, y, height=0.9, swing_right=True):
    px, py = m(x, y)
    gap = (
        f'<rect x="{px - 1.6:.1f}" y="{py:.1f}" width="3.2" '
        f'height="{height * SCALE:.1f}" fill="#f4f4f4" stroke="none"/>'
    )
    r = height * SCALE
    if swing_right:
        swing = (
            f'<path d="M {px:.1f} {py:.1f} A {r:.1f} {r:.1f} 0 0 1 {px + r:.1f} {py + r:.1f}" '
            f'fill="none" stroke="#666" stroke-width="0.8" stroke-dasharray="2 2"/>'
        )
        leaf = (
            f'<line x1="{px:.1f}" y1="{py:.1f}" x2="{px + r:.1f}" y2="{py:.1f}" '
            f'stroke="#2c3e50" stroke-width="1.4"/>'
        )
    else:
        swing = (
            f'<path d="M {px:.1f} {py:.1f} A {r:.1f} {r:.1f} 0 0 0 {px - r:.1f} {py + r:.1f}" '
            f'fill="none" stroke="#666" stroke-width="0.8" stroke-dasharray="2 2"/>'
        )
        leaf = (
            f'<line x1="{px:.1f}" y1="{py:.1f}" x2="{px - r:.1f}" y2="{py:.1f}" '
            f'stroke="#2c3e50" stroke-width="1.4"/>'
        )
    return gap + swing + leaf


def arrow_path(points, color, label_text=None, lx=None, ly=None):
    d = "M " + " L ".join(f"{m(x, y)[0]:.1f} {m(x, y)[1]:.1f}" for x, y in points)
    out = (
        f'<path d="{d}" fill="none" stroke="{color}" stroke-width="2.2" '
        f'stroke-dasharray="7 4" marker-end="url(#arrow-{color.replace("#", "")})"/>'
    )
    if label_text and lx is not None:
        out += label(lx, ly, label_text, size=11, weight="600", fill=color)
    return out


parts: list[str] = []
parts.append(
    f'''<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="{CANVAS_W}" height="{CANVAS_H}"
     viewBox="0 0 {CANVAS_W} {CANVAS_H}" font-family="WenQuanYi Micro Hei, Noto Sans CJK SC, sans-serif">
  <defs>
    <marker id="arrow-c0392b" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto">
      <path d="M0,0 L8,3 L0,6 Z" fill="#c0392b"/>
    </marker>
    <marker id="arrow-2471a3" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto">
      <path d="M0,0 L8,3 L0,6 Z" fill="#2471a3"/>
    </marker>
    <marker id="arrow-1e8449" markerWidth="8" markerHeight="8" refX="7" refY="3" orient="auto">
      <path d="M0,0 L8,3 L0,6 Z" fill="#1e8449"/>
    </marker>
    <pattern id="esdHatch" width="8" height="8" patternUnits="userSpaceOnUse">
      <path d="M0,8 L8,0" stroke="#9cc9a8" stroke-width="0.8"/>
    </pattern>
    <pattern id="solderHatch" width="8" height="8" patternUnits="userSpaceOnUse">
      <path d="M0,8 L8,0" stroke="#e0b07a" stroke-width="0.8"/>
    </pattern>
  </defs>
  <rect width="100%" height="100%" fill="#fafafa"/>
'''
)

# Title block
parts.append(
    f'''  <text x="{CANVAS_W / 2:.0f}" y="32" text-anchor="middle" font-size="22" font-weight="700" fill="#1a1a1a">嵌入式方案公司 2D 办公区示意平面图</text>
  <text x="{CANVAS_W / 2:.0f}" y="54" text-anchor="middle" font-size="12" fill="#555">示意尺寸 36 m × 20 m（约 720 m²） · 适用 30–80 人 · 静区办公 → 半静实验室 → 脏/热焊接室</text>
'''
)

# Outer building fill zones
# Public
parts.append(rect(0, 0, 36, 4.6, "#f3e6c8", sw=0))
# Corridor
parts.append(rect(0, 4.6, 36, 1.6, "#ececec", sw=0))
# Office
parts.append(rect(0, 6.2, 19.6, 5.8, "#d6e8f7", sw=0))
parts.append(rect(19.6, 6.2, 16.4, 5.8, "#c5dcf0", sw=0))
# Lab
parts.append(rect(0, 12.0, 21.0, 4.4, "#d4edda", sw=0))
parts.append(rect(21.0, 12.0, 5.4, 4.4, "#c8e6c0", sw=0))
parts.append(rect(26.4, 12.0, 5.2, 4.4, "#fff3cd", sw=0))
parts.append(rect(31.6, 12.0, 4.4, 4.4, "#e2d4f0", sw=0))
# Soldering
parts.append(rect(0, 16.4, 36, 3.6, "#f8d7b0", sw=0))
parts.append(f'<rect x="{mx(0):.1f}" y="{my(12.0):.1f}" width="{21 * SCALE:.1f}" height="{4.4 * SCALE:.1f}" fill="url(#esdHatch)" opacity="0.35"/>')
parts.append(f'<rect x="{mx(0):.1f}" y="{my(16.4):.1f}" width="{36 * SCALE:.1f}" height="{3.6 * SCALE:.1f}" fill="url(#solderHatch)" opacity="0.28"/>')

# --- public rooms ---
public = [
    (0.0, 0.0, 5.4, 4.6, "前台接待"),
    (5.4, 0.0, 8.2, 4.6, "样机展厅"),
    (13.6, 0.0, 6.4, 4.6, "大会议室"),
    (20.0, 0.0, 4.2, 4.6, "小会议室"),
    (24.2, 0.0, 4.4, 4.6, "经理室"),
    (28.6, 0.0, 3.8, 4.6, "茶歇 / 打印"),
    (32.4, 0.0, 3.6, 4.6, "卫生间 / 更衣"),
]
for x, y, w, h, name in public:
    parts.append(rect(x, y, w, h, "none", sw=1.4))
    parts.append(label(x + w / 2, y + 0.85, name, size=13))

# Reception furniture
parts.append(rect(0.6, 1.5, 2.4, 1.1, "#e8d5a8", stroke="#8a6d3b"))
parts.append(sublabel(1.8, 2.15, "前台", size=10))
parts.append(rect(3.2, 1.6, 1.6, 1.6, "#eee8d8", stroke="#8a6d3b"))
parts.append(sublabel(4.0, 2.5, "等候", size=10))
# Showroom tables
for sx in (6.2, 8.6, 11.0):
    parts.append(rect(sx, 1.6, 1.8, 1.2, "#efe6c8", stroke="#8a6d3b"))
parts.append(sublabel(9.5, 3.4, "样机展台", size=10))
# Meeting tables
parts.append(rect(14.8, 1.5, 3.8, 1.8, "#efe6c8", stroke="#8a6d3b"))
parts.append(sublabel(16.8, 2.5, "会议桌", size=10))
parts.append(rect(20.7, 1.6, 2.8, 1.6, "#efe6c8", stroke="#8a6d3b"))
# Manager
parts.append(rect(24.7, 1.4, 1.6, 0.8, "#efe6c8", stroke="#8a6d3b"))
parts.append(rect(26.6, 2.6, 1.4, 1.2, "#efe6c8", stroke="#8a6d3b"))
# Pantry
parts.append(rect(28.9, 1.3, 3.2, 0.6, "#efe6c8", stroke="#8a6d3b"))
parts.append(sublabel(30.5, 2.6, "水吧 / 打印机", size=10))
# Restrooms split
parts.append(f'<line x1="{mx(32.4):.1f}" y1="{my(2.3):.1f}" x2="{mx(36):.1f}" y2="{my(2.3):.1f}" stroke="#2c3e50" stroke-width="1"/>')
parts.append(sublabel(34.2, 1.3, "男卫", size=10))
parts.append(sublabel(34.2, 3.4, "女卫 / 更衣", size=10))

# Corridor label
parts.append(label(18.0, 5.5, "环形走廊  1.6 m   ·   客户止步于此后不再进入实验室 / 焊接室", size=12, fill="#555"))

# Internal public partitions already drawn; corridor south wall is office north wall.

# --- office partitions ---
parts.append(rect(0, 6.2, 19.6, 5.8, "none", sw=1.6))
parts.append(rect(19.6, 6.2, 16.4, 5.8, "none", sw=1.6))
parts.append(label(9.8, 6.85, "软件 / 固件开敞办公区（临西窗）", size=14))
parts.append(label(27.8, 6.85, "硬件工程师工位（靠近实验室）", size=14))

# Software 4-person clusters: 3 clusters
clusters_sw = [(1.0, 7.5), (7.0, 7.5), (1.0, 9.9), (7.0, 9.9)]
for cx, cy in clusters_sw:
    parts.append(desk(cx, cy))
    parts.append(desk(cx + 1.55, cy))
    parts.append(desk(cx, cy + 1.15))
    parts.append(desk(cx + 1.55, cy + 1.15))
    parts.append(chair(cx + 0.7, cy - 0.28))
    parts.append(chair(cx + 2.25, cy - 0.28))
    parts.append(chair(cx + 0.7, cy + 2.12))
    parts.append(chair(cx + 2.25, cy + 2.12))

# Collaboration table
parts.append(rect(14.0, 8.6, 3.6, 1.6, "#b9d4ea", stroke="#3d6f99"))
parts.append(sublabel(15.8, 9.5, "协作桌", size=11))

# Hardware clusters
clusters_hw = [(20.6, 7.5), (26.8, 7.5), (20.6, 9.9), (30.4, 9.9)]
for cx, cy in clusters_hw:
    parts.append(desk(cx, cy, fill="#eaf4fb"))
    parts.append(desk(cx + 1.55, cy, fill="#eaf4fb"))
    parts.append(desk(cx, cy + 1.15, fill="#eaf4fb"))
    parts.append(desk(cx + 1.55, cy + 1.15, fill="#eaf4fb"))
    parts.append(chair(cx + 0.7, cy - 0.28, fill="#6f93b3"))
    parts.append(chair(cx + 2.25, cy - 0.28, fill="#6f93b3"))
    parts.append(chair(cx + 0.7, cy + 2.12, fill="#6f93b3"))
    parts.append(chair(cx + 2.25, cy + 2.12, fill="#6f93b3"))

parts.append(sublabel(9.8, 11.65, "16 人组团工位  ·  过道 1.2 m", size=10, fill="#3d5a73"))
parts.append(sublabel(27.8, 11.65, "12 人组团工位  ·  就近进实验室", size=10, fill="#3d5a73"))

# West windows
for wy in (6.6, 8.0, 9.4, 10.8):
    parts.append(
        f'<rect x="{mx(0) - 4:.1f}" y="{my(wy):.1f}" width="5" height="{0.9 * SCALE:.1f}" fill="#a8d4ef" stroke="#2c6c9e" stroke-width="1"/>'
    )
parts.append(sublabel(-0.15, 9.1, "西窗", size=10, fill="#2c6c9e", anchor="end"))

# Glass partition office/lab
parts.append(
    f'<line x1="{mx(0):.1f}" y1="{my(12.0):.1f}" x2="{mx(36):.1f}" y2="{my(12.0):.1f}" '
    f'stroke="#2e86c1" stroke-width="3.2"/>'
)
parts.append(
    f'<line x1="{mx(0):.1f}" y1="{my(12.0):.1f}" x2="{mx(36):.1f}" y2="{my(12.0):.1f}" '
    f'stroke="#aed6f1" stroke-width="1.2"/>'
)
parts.append(label(12.5, 12.45, "玻璃隔断 + 门禁", size=11, fill="#1a5276"))

# --- lab rooms ---
parts.append(rect(0, 12.0, 21.0, 4.4, "none", sw=1.6))
parts.append(rect(21.0, 12.0, 5.4, 4.4, "none", sw=1.6))
parts.append(rect(26.4, 12.0, 5.2, 4.4, "none", sw=1.6))
parts.append(rect(31.6, 12.0, 4.4, 4.4, "none", sw=1.8))
parts.append(label(10.5, 12.7, "调试实验室（ESD 地板）", size=14))
parts.append(label(23.7, 12.7, "老化区", size=13))
parts.append(label(29.0, 12.7, "元器件仓", size=13))
parts.append(label(33.8, 12.7, "屏蔽小室", size=13))

# ESD benches north row
for bx in (0.6, 3.0, 5.4, 7.8, 10.2, 12.6, 15.0, 17.4):
    parts.append(rect(bx, 13.15, 2.0, 0.85, "#eaf6ee", stroke="#2d6a4f"))
    parts.append(
        f'<rect x="{mx(bx + 0.15):.1f}" y="{my(13.22):.1f}" width="{1.0 * SCALE:.1f}" height="{0.35 * SCALE:.1f}" fill="#4a4a4a"/>'
    )  # scope silhouette
parts.append(sublabel(10.5, 14.25, "示波器 / 电源 / 负载 调试台  ·  通道 ≥ 1.5 m", size=10, fill="#1e5631"))

# South row benches
for bx in (0.6, 3.0, 5.4, 7.8, 10.2, 12.6, 15.0, 17.4):
    parts.append(rect(bx, 15.15, 2.0, 0.85, "#eaf6ee", stroke="#2d6a4f"))

# Aging racks
for rx in (21.4, 22.8, 24.2):
    parts.append(rect(rx, 13.3, 1.1, 2.7, "#d5e8d0", stroke="#2d6a4f"))
parts.append(sublabel(23.7, 16.15, "老化架", size=10))

# Warehouse shelves
for sx in (26.8, 28.2, 29.6):
    parts.append(rect(sx, 13.3, 1.1, 2.7, "#ffe8a3", stroke="#9a7b0a"))
parts.append(sublabel(29.0, 16.15, "料架 / 防静电柜", size=10))

# RF room inner
parts.append(rect(32.1, 13.3, 3.4, 2.6, "#d7c7e8", stroke="#6c3483", sw=2))
parts.append(sublabel(33.8, 14.7, "RF / EMI", size=11, fill="#4a235a"))

# --- soldering rooms ---
solder_rooms = [
    (0.0, 16.4, 12.0, 3.6, "手工焊"),
    (12.0, 16.4, 8.0, 3.6, "返修 / BGA"),
    (20.0, 16.4, 5.4, 3.6, "清洗"),
    (25.4, 16.4, 5.2, 3.6, "锡膏 / 钢网"),
    (30.6, 16.4, 5.4, 3.6, "危化品柜 · 排烟"),
]
for x, y, w, h, name in solder_rooms:
    parts.append(rect(x, y, w, h, "none", sw=1.6))
    parts.append(label(x + w / 2, y + 0.7, name, size=13))

# Hand solder stations with fume arms
for i, sx in enumerate((0.6, 3.5, 6.4, 9.3)):
    parts.append(rect(sx, 17.5, 2.4, 1.9, "#fce5cd", stroke="#b86b1c"))
    px, py = m(sx + 1.2, 17.7)
    parts.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="7" fill="none" stroke="#7b4a12" stroke-width="1.4"/>')
    parts.append(sublabel(sx + 1.2, 18.6, f"焊台 {i + 1}", size=10))
# BGA
parts.append(rect(13.0, 17.5, 3.0, 1.9, "#fce5cd", stroke="#b86b1c"))
parts.append(rect(16.4, 17.5, 3.0, 1.9, "#fce5cd", stroke="#b86b1c"))
parts.append(sublabel(16.0, 18.55, "热风 / BGA 返修", size=10))
# Cleaning sink
parts.append(rect(21.2, 17.6, 3.0, 1.6, "#fce5cd", stroke="#b86b1c"))
parts.append(sublabel(22.7, 18.5, "清洗槽", size=10))
# Solder paste fridge
parts.append(rect(26.0, 17.5, 1.6, 1.8, "#d6eaf8", stroke="#1a5276"))
parts.append(rect(27.9, 17.5, 2.2, 1.8, "#fce5cd", stroke="#b86b1c"))
parts.append(sublabel(28.0, 19.55, "冰箱 / 钢网柜", size=10))
# Chemical + exhaust
parts.append(rect(31.2, 17.4, 1.8, 2.0, "#f9e79f", stroke="#b7950b", sw=1.6))
parts.append(rect(33.4, 17.4, 2.1, 2.0, "#d5d8dc", stroke="#5d6d7e"))
parts.append(sublabel(32.1, 18.5, "危化", size=10))
parts.append(sublabel(34.45, 18.5, "排烟机", size=10))

parts.append(label(18.0, 16.85, "焊接室（独立排烟 · 防静电地坪 · 与办公完全隔间）", size=12, fill="#7d4e00"))

# Outer wall
parts.append(rect(0, 0, 36, 20, "none", stroke="#1a1a1a", sw=3.2))

# Corridor north wall
parts.append(
    f'<line x1="{mx(0):.1f}" y1="{my(4.6):.1f}" x2="{mx(36):.1f}" y2="{my(4.6):.1f}" stroke="#2c3e50" stroke-width="1.6"/>'
)
parts.append(
    f'<line x1="{mx(0):.1f}" y1="{my(6.2):.1f}" x2="{mx(36):.1f}" y2="{my(6.2):.1f}" stroke="#2c3e50" stroke-width="1.6"/>'
)
# Office split
parts.append(
    f'<line x1="{mx(19.6):.1f}" y1="{my(6.2):.1f}" x2="{mx(19.6):.1f}" y2="{my(12.0):.1f}" stroke="#2c3e50" stroke-width="1.2" stroke-dasharray="6 3"/>'
)
# Lab / solder wall
parts.append(
    f'<line x1="{mx(0):.1f}" y1="{my(16.4):.1f}" x2="{mx(36):.1f}" y2="{my(16.4):.1f}" stroke="#2c3e50" stroke-width="2.2"/>'
)

# Doors
parts.append(door_gap_h(1.6, 0.0, 1.2))  # main entrance
parts.append(door_gap_h(7.2, 4.6, 1.0))  # showroom to corridor
parts.append(door_gap_h(15.4, 4.6, 1.0))
parts.append(door_gap_h(21.2, 4.6, 0.9))
parts.append(door_gap_h(25.4, 4.6, 0.9))
parts.append(door_gap_h(29.4, 4.6, 0.9))
parts.append(door_gap_h(33.4, 4.6, 0.9))
parts.append(door_gap_h(8.0, 6.2, 1.1))  # corridor to software
parts.append(door_gap_h(24.0, 6.2, 1.1))  # corridor to hardware
parts.append(door_gap_h(22.0, 12.0, 1.1))  # hardware to lab (access)
parts.append(door_gap_h(8.5, 12.0, 1.1))  # software side also has lab door? plan says hardware closer; keep one main + one secondary
parts.append(door_gap_h(10.0, 16.4, 1.0))  # lab to hand solder
parts.append(door_gap_h(14.5, 16.4, 1.0))  # lab to rework
parts.append(door_gap_v(21.0, 13.6, 0.9, swing_right=True))
parts.append(door_gap_v(26.4, 13.6, 0.9, swing_right=True))
parts.append(door_gap_v(31.6, 13.6, 0.9, swing_right=False))

# Access control marker
ax, ay = m(22.55, 11.55)
parts.append(f'<rect x="{ax:.1f}" y="{ay:.1f}" width="18" height="10" rx="2" fill="#1a5276"/>')
parts.append(f'<text x="{ax + 9:.1f}" y="{ay + 8:.1f}" text-anchor="middle" font-size="8" fill="white" font-weight="700">门禁</text>')

# Main entrance label
parts.append(label(2.2, -0.45, "主入口", size=12, fill="#c0392b"))

# Circulation
parts.append(
    arrow_path(
        [(2.2, 0.4), (2.2, 2.4), (8.8, 2.4), (8.8, 5.4), (16.8, 5.4), (22.0, 5.4)],
        "#c0392b",
        "访客动线（止于会议室）",
        11.5,
        4.0,
    )
)
parts.append(
    arrow_path(
        [(27.5, 9.4), (27.5, 11.4), (22.5, 11.4), (22.5, 14.4), (10.5, 14.4), (10.5, 17.8)],
        "#2471a3",
        "工程师动线  办公 → 调试 → 焊接 → 回实验室",
        18.2,
        14.85,
    )
)
parts.append(
    arrow_path(
        [(29.0, 15.5), (29.0, 16.0), (16.0, 16.0), (10.5, 16.0), (10.5, 17.6)],
        "#1e8449",
        "物料动线  元器件仓 → 焊接 / 调试",
        29.8,
        15.15,
    )
)

# Dimensions
def dim_h(x1, x2, y, text, outside=True):
    ypx = my(y)
    x1p, x2p = mx(x1), mx(x2)
    tick = 8 if outside else -8
    return (
        f'<line x1="{x1p:.1f}" y1="{ypx:.1f}" x2="{x2p:.1f}" y2="{ypx:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<line x1="{x1p:.1f}" y1="{ypx - 6:.1f}" x2="{x1p:.1f}" y2="{ypx + 6:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<line x1="{x2p:.1f}" y1="{ypx - 6:.1f}" x2="{x2p:.1f}" y2="{ypx + 6:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<text x="{(x1p + x2p) / 2:.1f}" y="{ypx + (18 if outside else -8):.1f}" text-anchor="middle" font-size="11" fill="#333">{text}</text>'
    )


def dim_v(y1, y2, x, text):
    xpx = mx(x)
    y1p, y2p = my(y1), my(y2)
    return (
        f'<line x1="{xpx:.1f}" y1="{y1p:.1f}" x2="{xpx:.1f}" y2="{y2p:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<line x1="{xpx - 6:.1f}" y1="{y1p:.1f}" x2="{xpx + 6:.1f}" y2="{y1p:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<line x1="{xpx - 6:.1f}" y1="{y2p:.1f}" x2="{xpx + 6:.1f}" y2="{y2p:.1f}" stroke="#333" stroke-width="0.9"/>'
        f'<text x="{xpx - 10:.1f}" y="{(y1p + y2p) / 2 + 4:.1f}" text-anchor="end" font-size="11" fill="#333">{text}</text>'
    )


parts.append(dim_h(0, 36, 20.55, "36.0 m"))
parts.append(dim_v(0, 20, -0.55, "20.0 m"))
parts.append(dim_v(0, 4.6, 36.7, "对外 4.6 m"))
parts.append(dim_v(6.2, 12.0, 36.7, "办公 5.8 m"))
parts.append(dim_v(12.0, 16.4, 36.7, "实验 4.4 m"))
parts.append(dim_v(16.4, 20.0, 36.7, "焊接 3.6 m"))

# North arrow
nx, ny = 1248, 118
parts.append(
    f'''  <g>
    <polygon points="{nx},{ny - 28} {nx - 10},{ny + 8} {nx},{ny} {nx + 10},{ny + 8}" fill="#1a1a1a"/>
    <text x="{nx}" y="{ny + 24}" text-anchor="middle" font-size="13" font-weight="700">N</text>
  </g>
'''
)

# Scale bar 0-5 m
sx0, sy0 = 48, 640
parts.append(
    f'''  <g>
    <text x="{sx0}" y="{sy0 - 8}" font-size="11" fill="#333">比例尺  1 : 约 42（示意）</text>
    <rect x="{sx0}" y="{sy0}" width="{5 * SCALE}" height="8" fill="none" stroke="#111" stroke-width="1"/>
    <rect x="{sx0}" y="{sy0}" width="{SCALE}" height="8" fill="#111"/>
    <rect x="{sx0 + 2 * SCALE}" y="{sy0}" width="{SCALE}" height="8" fill="#111"/>
    <rect x="{sx0 + 4 * SCALE}" y="{sy0}" width="{SCALE}" height="8" fill="#111"/>
    <text x="{sx0}" y="{sy0 + 22}" font-size="10">0</text>
    <text x="{sx0 + 5 * SCALE}" y="{sy0 + 22}" font-size="10" text-anchor="middle">5 m</text>
  </g>
'''
)

# Legend
lx, ly = 940, 64
legend_items = [
    ("#f3e6c8", "对外区：前台 / 展厅 / 会议"),
    ("#d6e8f7", "办公区（静）：软件固件工位"),
    ("#c5dcf0", "办公区（静）：硬件工位"),
    ("#d4edda", "实验室（半静）：调试 / ESD"),
    ("#c8e6c0", "老化区"),
    ("#fff3cd", "元器件仓 / 样机架"),
    ("#e2d4f0", "屏蔽小室（RF / EMI）"),
    ("#f8d7b0", "焊接室（脏 / 热 / 独立排烟）"),
    ("#ececec", "环形走廊"),
]
parts.append(f'<rect x="{lx}" y="{ly}" width="370" height="430" rx="8" fill="white" stroke="#ccc" stroke-width="1"/>')
parts.append(f'<text x="{lx + 16}" y="{ly + 28}" font-size="15" font-weight="700">图例与设计要点</text>')
for i, (color, text) in enumerate(legend_items):
    yy = ly + 48 + i * 26
    parts.append(f'<rect x="{lx + 16}" y="{yy}" width="22" height="14" fill="{color}" stroke="#555"/>')
    parts.append(f'<text x="{lx + 46}" y="{yy + 12}" font-size="12">{text}</text>')

notes = [
    "红虚线：访客  前台 → 展厅 → 会议室",
    "蓝虚线：工程师  办公 → 实验室 → 焊接室",
    "绿虚线：物料  仓库 → 焊接 / 调试",
    "焊接室必须独立成间，禁止与开敞办公连通",
    "实验室与办公用玻璃隔断 + 门禁",
    "硬件工位贴实验室，减少抱板走动",
    "客户参观不穿越焊接室与调试区",
    "主通道 1.5–1.8 m，实验室通道 ≥ 1.5 m",
]
for i, t in enumerate(notes):
    yy = ly + 290 + i * 18
    parts.append(f'<text x="{lx + 16}" y="{yy}" font-size="11" fill="#333">· {t}</text>')

# Footer notes
parts.append(
    f'''  <text x="52" y="690" font-size="12" font-weight="700" fill="#1a1a1a">面积配比（嵌入式方案公司，非纯工厂）</text>
  <text x="52" y="710" font-size="12" fill="#333">办公 50–60%　·　实验室 + 焊接 30–40%　·　会议 / 配套 10–15%　｜　本图约：办公 42%　实验室 22%　焊接 18%　对外+走廊 18%</text>
  <text x="52" y="732" font-size="12" fill="#333">参考：信步科技福田（办公一侧 / 实验室一侧 / 环形动线）· Analog Devices 罗利（实验室贴外墙、会议室居中）· Renesas 班加罗尔（客户动线与实验室双入口隔离）</text>
  <text x="52" y="754" font-size="11" fill="#666">本图为内部讨论用示意平面，非施工图。若有实际轴网、层高、是否含 SMT 小线，应按实测尺寸深化。</text>
'''
)

parts.append("</svg>\n")

out = Path(__file__).with_name("floor-plan.svg")
out.write_text("".join(parts), encoding="utf-8")
print(f"wrote {out}")
