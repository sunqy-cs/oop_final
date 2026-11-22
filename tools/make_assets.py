# 生成 GUI 用的棋盘木纹和棋子图片
import math, random
from PIL import Image, ImageDraw, ImageFilter

OUT = "gui/assets/"
random.seed(7)

def wood(w=800, h=800):
    # 细密的竖向木纹：每列一个随机纹理值，再随行缓慢弯曲
    col = [random.random() for _ in range(w + 40)]
    for _ in range(3):
        col = [(col[i - 1] + col[i] + col[(i + 1) % len(col)]) / 3 for i in range(len(col))]
    img = Image.new("RGB", (w, h))
    px = img.load()
    for y in range(h):
        shift = 12 * math.sin(y * 0.006) + 5 * math.sin(y * 0.021)
        for x in range(w):
            g = col[int(x + 20 + shift) % len(col)]
            v = 0.90 + 0.12 * (g - 0.5) + 0.02 * random.random()
            px[x, y] = (min(255, int(232 * v)), min(255, int(188 * v)), min(255, int(122 * v)))
    return img.filter(ImageFilter.GaussianBlur(0.6))

def stone(color, d=256):
    s = 4
    big = Image.new("RGBA", (d * s, d * s), (0, 0, 0, 0))
    px = big.load()
    R = d * s / 2 - 2 * s
    cx = cy = d * s / 2
    hx, hy = cx - R * 0.35, cy - R * 0.4
    for y in range(d * s):
        for x in range(d * s):
            if (x - cx) ** 2 + (y - cy) ** 2 > R * R:
                continue
            h = math.hypot(x - hx, y - hy) / (R * 1.6)
            h = min(h, 1.0)
            if color == "black":
                v = int(95 * (1 - h) ** 2 + 18)
                px[x, y] = (v, v, v + 4, 255)
            else:
                v = int(255 - 70 * h ** 1.5)
                px[x, y] = (v, v, int(v * 0.97), 255)
    return big.resize((d, d), Image.LANCZOS)

wood().save(OUT + "board_wood.png")
stone("black").save(OUT + "stone_black.png")
stone("white").save(OUT + "stone_white.png")
print("ok")
