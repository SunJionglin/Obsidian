#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""离散数学笔记配图（Pillow 手绘）。用法：python draw_discrete.py [输出目录]"""
import sys, math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(sys.argv[1] if len(sys.argv) > 1 else "./图")
OUT.mkdir(parents=True, exist_ok=True)

FONT = "/System/Library/Fonts/Hiragino Sans GB.ttc"
F = lambda s: ImageFont.truetype(FONT, s, index=0)

INK = (33, 41, 54)
BLUE = (58, 92, 138)
AMBER = (196, 132, 45)
GREEN = (66, 132, 76)
RED = (170, 70, 60)
GREY = (120, 130, 142)
BG_BLUE = (233, 240, 250)
BG_AMBER = (253, 243, 228)
BG_GREEN = (232, 244, 233)
BG_GREY = (242, 244, 247)
W, H = 1200, 720


def canvas(title=None):
    img = Image.new("RGB", (W, H), (255, 255, 255))
    d = ImageDraw.Draw(img)
    if title:
        d.text((40, 28), title, font=F(30), fill=INK)
    return img, d


def node(d, x, y, label, r=26, fill=BG_BLUE, edge=BLUE, fs=22):
    d.ellipse([x - r, y - r, x + r, y + r], fill=fill, outline=edge, width=3)
    f = F(fs)
    bb = d.textbbox((0, 0), label, font=f)
    d.text((x - (bb[2] - bb[0]) / 2, y - (bb[3] - bb[1]) / 2 - 2), label, font=f, fill=INK)


def edge(d, p, q, color=GREY, width=3):
    d.line([p, q], fill=color, width=width)


def arrow(d, p, q, color=GREY, width=3, head=12):
    d.line([p, q], fill=color, width=width)
    ang = math.atan2(q[1] - p[1], q[0] - p[0])
    for s in (0.45, -0.45):
        d.line([q, (q[0] - head * math.cos(ang - s), q[1] - head * math.sin(ang - s))],
               fill=color, width=width)


def box(d, xy, text, fill=BG_GREY, edge=GREY, fs=20, pad=14):
    f = F(fs)
    lines = text.split("\n")
    bb = d.multiline_textbbox((0, 0), text, font=f, spacing=6)
    w, h = bb[2] - bb[0] + 2 * pad, bb[3] - bb[1] + 2 * pad
    x, y = xy
    d.rounded_rectangle([x, y, x + w, y + h], radius=10, fill=fill, outline=edge, width=2)
    d.multiline_text((x + pad, y + pad - bb[1]), text, font=f, fill=INK, spacing=6)
    return (x, y, x + w, y + h)


# ---------------------------------------------------------------- 1 哈斯图
def hasse():
    img, d = canvas("整除偏序 {1,2,3,4,6,12} 的哈斯图")
    pos = {
        "1": (600, 610), "2": (430, 470), "3": (770, 470),
        "4": (380, 300), "6": (620, 300), "12": (600, 140),
    }
    for a, b in [("1", "2"), ("1", "3"), ("2", "4"), ("2", "6"), ("3", "6"), ("4", "12"), ("6", "12")]:
        edge(d, pos[a], (pos[b][0], pos[b][1] + 26), color=BLUE, width=3)
    for k, (x, y) in pos.items():
        node(d, x, y, k)
    d.text((60, 120), "盖住关系只有 7 条边\n传递边一律省掉", font=F(18), fill=GREY, spacing=6)
    d.text((930, 300), "最大元 12\n最小元 1", font=F(18), fill=AMBER, spacing=6)
    d.text((930, 380), "极大元 12\n极小元 1", font=F(18), fill=GREEN, spacing=6)
    img.save(OUT / "哈斯图-整除关系.png", dpi=(200, 200))


# ---------------------------------------------------------------- 2 容斥
def inclusion():
    img, d = canvas("三集合容斥：|A∪B∪C| = Σ|A| - Σ|A∩B| + |A∩B∩C|")
    cx, cy, R = 600, 380, 190
    centers = [(cx - 95, cy - 40), (cx + 95, cy - 40), (cx, cy + 100)]
    cols = [BLUE, AMBER, GREEN]
    for (x, y), c in zip(centers, cols):
        d.ellipse([x - R, y - R, x + R, y + R], outline=c, width=4)
    d.text((300, 250), "A", font=F(26), fill=BLUE)
    d.text((935, 330), "B", font=F(26), fill=AMBER)
    d.text((590, 560), "C", font=F(26), fill=GREEN)
    d.text((60, 620), "符号交替：加单集合，减两两交，加三交", font=F(18), fill=GREY)
    img.save(OUT / "容斥-三集合文氏图.png", dpi=(200, 200))


# ---------------------------------------------------------------- 3 树的等价定义
def tree_equiv():
    img, d = canvas("树的六个等价定义（每两条都能互推）")
    texts = [
        "① G 连通且无圈",
        "② G 无圈，且 |E| = |V| - 1",
        "③ G 连通，且 |E| = |V| - 1",
        "④ 任意两点间有唯一通路",
        "⑤ 无圈，加任一条新边得唯一圈",
        "⑥ 任删一条边即不连通",
    ]
    pts = [(240, 180), (860, 180), (240, 360), (860, 360), (240, 540), (860, 540)]
    for (x, y), t in zip(pts, texts):
        box(d, (x - 190, y - 45), t, fs=21)
    # 中心
    d.ellipse([W // 2 - 60, 330, W // 2 + 60, 450], fill=BG_BLUE, outline=BLUE, width=3)
    d.text((W // 2 - 40, 375), "等\n价", font=F(22), fill=BLUE, spacing=4)
    for (x, y) in pts:
        edge(d, (x, y), (W // 2 + (-60 if x < W // 2 else 60), 390), color=(200, 208, 220), width=2)
    d.text((60, 660), "考试只认两条产线：无圈 + 边数；或连通 + 边数", font=F(18), fill=GREY)
    img.save(OUT / "树-六个等价定义.png", dpi=(200, 200))


# ---------------------------------------------------------------- 4 七桥
def bridges():
    img, d = canvas("柯尼斯堡七桥：四个奇度点，欧拉回路不存在")
    # 四块地
    pos = {"A": (330, 230), "B": (760, 190), "C": (250, 500), "D": (700, 520)}
    edges = [("A", "B"), ("A", "B"), ("A", "C"), ("A", "C"), ("A", "D"), ("B", "D"), ("C", "D")]
    offs = {}
    for i, (a, b) in enumerate(edges):
        p, q = pos[a], pos[b]
        key = tuple(sorted([a, b]))
        k = offs.get(key, 0)
        offs[key] = k + 1
        dx, dy = q[0] - p[0], q[1] - p[1]
        L = math.hypot(dx, dy)
        nx, ny = -dy / L * 14 * (k - 0.5), dx / L * 14 * (k - 0.5)
        p2 = (p[0] + nx, p[1] + ny)
        q2 = (q[0] + nx, q[1] + ny)
        edge(d, p2, q2, color=AMBER, width=4)
    for k, (x, y) in pos.items():
        node(d, x, y, k, r=40, fill=BG_GREEN, edge=GREEN, fs=24)
    d.text((60, 120), "A 度 5，B 度 3\nC 度 3，D 度 3", font=F(20), fill=RED, spacing=8)
    d.text((60, 640), "奇度点 4 个，故 既无欧拉回路也无欧拉通路", font=F(20), fill=GREY)
    img.save(OUT / "七桥-四个奇度点.png", dpi=(200, 200))


# ---------------------------------------------------------------- 5 平面图
def planar():
    img, d = canvas("K4 可平面嵌入，K5 不能（边数上界 E ≤ 3V - 6 也挡得住）")
    # K4 平面嵌入：三角形 + 中心
    d.text((70, 110), "K4：平面嵌入", font=F(22), fill=BLUE)
    a = (190, 560); b = (450, 560); c = (320, 300); o = (320, 440)
    for p, q in [(a, b), (b, c), (c, a), (a, o), (b, o), (c, o)]:
        edge(d, p, q, color=BLUE, width=3)
    for p, t in [(a, "A"), (b, "B"), (c, "C"), (o, "D")]:
        node(d, p[0], p[1], t, r=22)
    d.text((150, 600), "6 条边，4 个面", font=F(18), fill=GREY)
    # K5：五边形 + 五角星，必有交叉
    d.text((700, 110), "K5：五角星必有交叉", font=F(22), fill=AMBER)
    cx, cy, R = 900, 420, 170
    vs = [(cx + R * math.cos(math.radians(90 + 72 * i)), cy - R * math.sin(math.radians(90 + 72 * i))) for i in range(5)]
    for i in range(5):
        edge(d, vs[i], vs[(i + 1) % 5], color=AMBER, width=3)
        edge(d, vs[i], vs[(i + 2) % 5], color=RED, width=3)
    for i, p in enumerate(vs):
        node(d, p[0], p[1], str(i + 1), r=20, fill=BG_AMBER, edge=AMBER)
    d.text((700, 620), "K5 的 E = 10 > 3·5 - 6 = 9", font=F(20), fill=RED)
    img.save(OUT / "平面图-K4与K5.png", dpi=(200, 200))


# ---------------------------------------------------------------- 6 二分图匹配
def matching():
    img, d = canvas("二分图最大匹配（粗线）；Hall 定理保证完美匹配存在")
    L = [("u1", (320, 220)), ("u2", (320, 360)), ("u3", (320, 500))]
    R = [("v1", (820, 220)), ("v2", (820, 360)), ("v3", (820, 500))]
    E = [("u1", "v1"), ("u1", "v2"), ("u2", "v2"), ("u2", "v3"), ("u3", "v3")]
    match = {("u1", "v1"), ("u2", "v2"), ("u3", "v3")}
    pos = dict(L + R)
    for a, b in E:
        col = GREEN if (a, b) in match else GREY
        edge(d, pos[a], pos[b], color=col, width=6 if col == GREEN else 2)
    for name, p in L + R:
        node(d, p[0], p[1], name, r=28, fill=BG_BLUE if p[0] < 600 else BG_GREEN,
             edge=BLUE if p[0] < 600 else GREEN)
    d.text((60, 620), "左侧 3 人全配上 ，故 完美匹配；粗线为匹配边", font=F(20), fill=GREY)
    img.save(OUT / "二分图-最大匹配.png", dpi=(200, 200))


# ---------------------------------------------------------------- 7 拉格朗日陪集
def coset():
    img, d = canvas("拉格朗日定理：G 被 H 的陪集等分，|G| = |H|·[G:H]")
    cx, cy, R = 600, 400, 220
    d.ellipse([cx - R, cy - R, cx + R, cy + R], outline=BLUE, width=4)
    d.text((cx - R + 30, cy - R + 25), "G", font=F(26), fill=BLUE)
    labels = ["H", "aH", "bH"]
    for k, lb in enumerate(labels):
        ang = math.radians(120 * k - 90)
        x, y = cx + R * 0.55 * math.cos(ang), cy + R * 0.55 * math.sin(ang)
        d.ellipse([x - 78, y - 50, x + 78, y + 50], outline=AMBER, width=3, fill=BG_AMBER)
        bb = d.textbbox((0, 0), lb, font=F(26))
        d.text((x - (bb[2] - bb[0]) / 2, y - (bb[3] - bb[1]) / 2 - 3), lb, font=F(26), fill=AMBER)
    d.text((60, 650), "陪集大小都等于 |H|，互不相交，并满整个 G", font=F(20), fill=GREY)
    img.save(OUT / "拉格朗日-陪集分解.png", dpi=(200, 200))




# ---------------------------------------------------------------- 8 芬诺平面
def fano():
    img, d = canvas("芬诺平面：7 点 7 线，每线 3 点，任意两点恰共一线")
    A, B, C = (600, 210), (330, 610), (870, 610)
    M1, M2, M3 = ((A[0] + B[0]) // 2, (A[1] + B[1]) // 2), ((B[0] + C[0]) // 2, (B[1] + C[1]) // 2), ((C[0] + A[0]) // 2, (C[1] + A[1]) // 2)
    O = (600, 477)
    pts = [("1", A), ("2", B), ("3", C), ("4", M2), ("5", M3), ("6", M1), ("7", O)]
    for p, q in [(A, B), (B, C), (C, A), (A, M2), (B, M3), (C, M1)]:
        edge(d, p, q, color=BLUE, width=3)
    cx, cy, R = 600, 477, 151
    d.ellipse([cx - R, cy - R, cx + R, cy + R], outline=BLUE, width=3)
    for name, (x, y) in pts:
        node(d, x, y, name, r=22, fill=BG_BLUE, edge=BLUE)
    d.text((60, 660), "七条线：三条边、三条中线、一个内切圆", font=F(18), fill=GREY)
    img.save(OUT / "芬诺平面-七个点.png", dpi=(200, 200))


# ---------------------------------------------------------------- 9 DFA
def dfa():
    img, d = canvas("识别 (0|1)*01 的 DFA：读到最后两位是 01 才接受")
    q0, q1, q2 = (270, 360), (620, 360), (970, 360)
    R = 42
    # 起始箭头
    arrow(d, (140, 360), (q0[0] - R - 12, 360), color=GREEN, width=4)
    d.text((110, 316), "start", font=F(18), fill=GREEN)
    # 前进边 q0 --0--> q1 --1--> q2
    arrow(d, (q0[0] + R + 6, 360), (q1[0] - R - 12, 360), color=GREY, width=3)
    d.text((445, 316), "0", font=F(22), fill=INK)
    arrow(d, (q1[0] + R + 6, 360), (q2[0] - R - 12, 360), color=GREY, width=3)
    d.text((795, 316), "1", font=F(22), fill=INK)
    # 自环：q0 读 1、q1 读 0 原地不动（q2 无自环）
    for x, lab in [(q0[0], "1"), (q1[0], "0")]:
        d.arc([x - 55, 360 - 150, x + 55, 360 - 25], start=200, end=340, fill=GREY, width=3)
        arrow(d, (x - 42, 360 - 138), (x - 24, 360 - 112), color=GREY, width=3)
        d.text((x - 12, 360 - 205), lab, font=F(22), fill=INK)

    # 回边：q2 读 0 回 q1、读 1 回 q0（贝塞尔曲线从下方绕回）
    def back(p0, c, p2, lab, lp):
        pts = []
        for i in range(61):
            t = i / 60
            pts.append(((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * c[0] + t ** 2 * p2[0],
                        (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * c[1] + t ** 2 * p2[1]))
        d.line(pts, fill=GREY, width=3, joint="curve")
        ang = math.atan2(pts[-1][1] - pts[-5][1], pts[-1][0] - pts[-5][0])
        for s in (0.45, -0.45):
            d.line([pts[-1], (pts[-1][0] - 13 * math.cos(ang - s), pts[-1][1] - 13 * math.sin(ang - s))],
                   fill=GREY, width=3)
        d.text(lp, lab, font=F(22), fill=INK)

    back((934, 381), (790, 535), (656, 381), "0", (752, 505))
    back((940, 390), (620, 650), (296, 388), "1", (556, 600))

    for x, name in [(q0[0], "q0"), (q1[0], "q1"), (q2[0], "q2")]:
        y = 360
        r = R if name != "q2" else R + 4
        d.ellipse([x - r, y - r, x + r, y + r], fill=BG_BLUE, outline=BLUE, width=3)
        if name == "q2":
            d.ellipse([x - r + 8, y - r + 8, x + r - 8, y + r - 8], outline=BLUE, width=2)
        f = F(22)
        bb = d.textbbox((0, 0), name, font=f)
        d.text((x - (bb[2] - bb[0]) / 2, y - (bb[3] - bb[1]) / 2 - 2), name, font=f, fill=INK)
    d.text((60, 650), "双圈是接受状态；q2 读完 1 回 q0、读完 0 回 q1，只有停在 q2 才接受", font=F(18), fill=GREY)
    img.save(OUT / "DFA-识别01结尾.png", dpi=(200, 200))


if __name__ == "__main__":
    for fn in (hasse, inclusion, tree_equiv, bridges, planar, matching, coset, fano, dfa):
        fn()
    print("done:", OUT)
