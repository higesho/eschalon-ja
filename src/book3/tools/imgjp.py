# 文字入り画像の日本語版を作る: python tools/imgjp.py [名前 ...]
#   原画 work/pak/gfx/<名前>.png → work/gfx_jp/<名前>.png（仕様は tools/img_spec.py）。配る差分は tools/mkdiff.py で作る
import os, sys, importlib
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont, ImageFilter
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
FONTS = {
    'klee': os.path.join(ROOT, 'work', 'fonts', 'KleeOne-SemiBold.ttf'),
    'goth': os.path.join(ROOT, 'work', 'fonts', 'BIZUDPGothic-Regular.ttf'),
    'gothb': os.path.join(ROOT, 'work', 'fonts', 'BIZUDPGothic-Bold.ttf'),
}
OUT = os.path.join(ROOT, 'work', 'gfx_jp')
SS = 4   # 縮小前の倍率（なめらかに描くため）

def font(name, size): return ImageFont.truetype(FONTS[name], size)

def clear(im, box):
    a = np.array(im); x0, y0, x1, y1 = box; a[y0:y1, x0:x1] = 0
    return Image.fromarray(a)

def inpaint(im, box, thr=40, grow=2, radius=3, mode='dev'):
    """box 内の文字の画素を周りの地で埋める。mode=dev: 中央値からの差で文字を拾う / all: 箱全体"""
    a = np.array(im.convert('RGBA'))
    x0, y0, x1, y1 = box
    rgb = a[:, :, :3].copy()
    sub = rgb[y0:y1, x0:x1].astype(int)
    lum = sub.sum(2) / 3
    if mode == 'all':
        m = np.ones(sub.shape[:2], np.uint8)
    elif mode == 'bright':
        m = (lum > thr).astype(np.uint8)
    elif mode == 'yellow':
        m = ((sub[:, :, 0] - sub[:, :, 2]) > thr).astype(np.uint8)
    elif mode == 'ydark':
        m = (((sub[:, :, 0] - sub[:, :, 2]) > thr) & (lum > 90) | (lum < 38)).astype(np.uint8)
    elif mode == 'dark':
        m = (lum < thr).astype(np.uint8)
    elif mode == 'lohi':
        m = ((lum < thr) | (lum > 205)).astype(np.uint8)
    else:
        med = np.median(sub.reshape(-1, 3), axis=0)
        m = (np.abs(sub - med).sum(2) > thr).astype(np.uint8)
    if grow: m = cv2.dilate(m, np.ones((2 * grow + 1, 2 * grow + 1), np.uint8))
    mask = np.zeros(rgb.shape[:2], np.uint8); mask[y0:y1, x0:x1] = m * 255
    bgr = cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR)
    res = cv2.inpaint(bgr, mask, radius, cv2.INPAINT_TELEA)
    a[:, :, :3] = cv2.cvtColor(res, cv2.COLOR_BGR2RGB)
    return Image.fromarray(a)

def clearif(im, box, keep):
    """box 内で keep(r,g,b,a) が偽の画素を透明にする（赤い枠だけ残す等）"""
    a = np.array(im.convert('RGBA')).astype(int); x0, y0, x1, y1 = box
    sub = a[y0:y1, x0:x1]
    k = keep(sub[:, :, 0], sub[:, :, 1], sub[:, :, 2], sub[:, :, 3])
    sub[~k] = 0; a[y0:y1, x0:x1] = sub
    return Image.fromarray(a.astype(np.uint8))

def samp(name, box, thr=60, lo=70, hi=255):
    """原画の box 内の文字色（地の中央値から離れ、明るさが lo..hi の画素の中央値）"""
    a = np.array(Image.open(os.path.join(ROOT, 'work', 'pak', 'gfx', name + '.png')).convert('RGBA')).astype(int)
    x0, y0, x1, y1 = box; sub = a[y0:y1, x0:x1].reshape(-1, 4)
    sub = sub[sub[:, 3] > 200][:, :3]
    med = np.median(sub, axis=0); lum = sub.sum(1) / 3
    sel = sub[(np.abs(sub - med).sum(1) > thr) & (lum >= lo) & (lum <= hi)]
    if len(sel) == 0: return (255, 255, 255)
    return tuple(int(v) for v in np.median(sel, axis=0))

def rowfill(im, box, side=5, gap=1):
    """box を、左右の外側 side 列の色を行ごとに横へ補間して塗る（ボタン地の文字消し）"""
    a = np.array(im.convert('RGBA')).astype(float); x0, y0, x1, y1 = box
    for y in range(y0, y1):
        l = a[y, x0 - gap - side:x0 - gap].mean(0); r = a[y, x1 + gap:x1 + gap + side].mean(0)
        t = np.linspace(0, 1, x1 - x0)[:, None]
        a[y, x0:x1] = l * (1 - t) + r * t
    return Image.fromarray(a.clip(0, 255).astype(np.uint8))

def rowtile(im, box, sx0, sx1, blur=0):
    """box の各行を、同じ行の x=sx0..sx1 の画素を折り返して並べたもので埋める（横木目の板の文字消し）"""
    a = np.array(im.convert('RGBA')); x0, y0, x1, y1 = box
    src = a[y0:y1, sx0:sx1]
    tile = np.concatenate([src, src[:, ::-1]], axis=1)
    n = (x1 - x0) // tile.shape[1] + 1
    a[y0:y1, x0:x1] = np.tile(tile, (1, n, 1))[:, :x1 - x0]
    return Image.fromarray(a)

def runfill(im, box, lo=115, hi=205, grow=2):
    """box 内の文字の画素（明るさ lo 未満か hi 超）を、行ごとに左右の地の画素を折り返して混ぜたもので埋める（横木目の文字消し）"""
    a = np.array(im.convert('RGBA')).astype(float); x0, y0, x1, y1 = box
    lum = a[y0:y1, x0:x1, :3].sum(2) / 3
    m = ((lum < lo) | (lum > hi)).astype(np.uint8)
    if grow: m = cv2.dilate(m, np.ones((2 * grow + 1, 2 * grow + 1), np.uint8))
    m = m.astype(bool)
    for yy in range(y1 - y0):
        row = a[y0 + yy]; mr = m[yy]; x = 0; W = x1 - x0
        while x < W:
            if not mr[x]: x += 1; continue
            s0 = x
            while x < W and mr[x]: x += 1
            L = x0 + s0; R = x0 + x; n = R - L
            for i in range(n):
                t = (i + 1) / (n + 1)
                lp = row[max(0, L - 1 - i)] if L - 1 - i >= 0 else row[L - 1]
                rp = row[min(row.shape[0] - 1, R + (n - 1 - i))]
                row[L + i] = lp * (1 - t) + rp * t
    return Image.fromarray(a.clip(0, 255).astype(np.uint8))

def copy(im, src, dst):
    """src の箱を dst の左上へ写す（きれいな地を持ってくる）"""
    x0, y0, x1, y1 = src
    piece = im.crop(src); im = im.copy(); im.paste(piece, dst); return im

def grad(h, stops):
    """縦グラデーション: stops=[(0..1,(r,g,b)),...]"""
    ys = np.linspace(0, 1, h)
    out = np.zeros((h, 3))
    for i in range(3):
        out[:, i] = np.interp(ys, [s for s, c in stops], [c[i] for s, c in stops])
    return out

STYLES = {
    'gold': dict(fill=[(0, (255, 248, 190)), (0.45, (240, 215, 120)), (1, (170, 95, 15))], outline=(0, 0, 0), ow=2),
    'gold_hi': dict(fill=[(0, (255, 255, 235)), (0.5, (255, 245, 150)), (1, (255, 205, 40))], glow=(255, 130, 0), gr=4),
    'gold_s': dict(fill=[(0, (255, 240, 170)), (0.5, (235, 205, 110)), (1, (185, 130, 40))], outline=(20, 14, 4), ow=1),
    'blue': dict(fill=[(0, (190, 220, 255)), (1, (70, 120, 230))], outline=(0, 0, 0), ow=2),
    'carve': dict(fill=[(0, (34, 28, 20)), (0.5, (18, 15, 10)), (1, (28, 23, 16))], outline=(96, 80, 56), ow=1),
    'fire': dict(fill=[(0, (255, 255, 235)), (0.5, (255, 235, 150)), (1, (255, 170, 80))], outline=(200, 30, 0), ow=1, glow=(255, 0, 0), gr=3),
    'amber': dict(fill=[(0, (255, 236, 150)), (0.5, (250, 190, 70)), (1, (220, 120, 20))], outline=(50, 22, 0), ow=2),
    'ice': dict(fill=[(0, (255, 255, 255)), (1, (205, 215, 255))], glow=(70, 70, 255), gr=4),
    'blue_hi': dict(fill=[(0, (230, 245, 255)), (1, (90, 170, 255))], glow=(30, 90, 255), gr=4),
}

NO_START = set('、。，．・：；？！ー」』）】〉》…ぁぃぅぇぉっゃゅょァィゥェォッャュョ’”,.:;!?)')
NO_END = set('「『（【〈《‘“(')

def parse(s):
    """{#rrggbb:文字} で部分の色を変える"""
    out = []; i = 0
    while i < len(s):
        if s.startswith('{#', i):
            j = s.index(':', i); e = s.index('}', j)
            col = tuple(int(s[i + 2 + k * 2:i + 4 + k * 2], 16) for k in range(3))
            out += [(c, col) for c in s[j + 1:e]]; i = e + 1
        else:
            out.append((s[i], None)); i += 1
    return out

def units(chars):
    """改行できる単位に分ける（英数字の並びは切らない）"""
    us = []; cur = []
    for ch in chars:
        c = ch[0]
        if c.isascii() and (c.isalnum() or c in "'-%+") and cur and cur[-1][0].isascii() and (cur[-1][0].isalnum() or cur[-1][0] in "'-%+"):
            cur.append(ch); continue
        if cur: us.append(cur)
        cur = [ch]
    if cur: us.append(cur)
    # 行頭禁則の字は前へ、行末禁則の字は後ろへくっつける
    out = []
    for u in us:
        if out and (u[0][0] in NO_START or out[-1][-1][0] in NO_END): out[-1] = out[-1] + u
        else: out.append(u)
    return out

def layout(chars, f, W, wrap):
    lines = []; cur = []
    for para in split_nl(chars):
        if not wrap: lines.append(para); continue
        cur = []
        for u in units(para):
            if u == [(' ', None)] and not cur: continue
            t = ''.join(c for c, _ in cur + u)
            if cur and f.getlength(t.rstrip()) > W * SS: lines.append(cur); cur = [] if u[0][0] == ' ' else list(u)
            else: cur += u
        lines.append(cur)
    return [l[:-1] if l and l[-1][0] == ' ' else l for l in lines]

def split_nl(chars):
    out = [[]]
    for ch in chars:
        if ch[0] == '\n': out.append([])
        else: out[-1].append(ch)
    return out

def text(im, s, box, fnt='klee', size=24, style=None, color=(255, 255, 255), outline=None, ow=1, shadow=None,
         align='center', valign='center', glow=None, gr=3, minsize=7, spacing=2, bold=0, wrap=False, lh=1.0):
    """box に収まるように（大きすぎれば縮めて）文字列を描く。\\n で改行、wrap=True で自動改行、{#rrggbb:…} で部分色"""
    x0, y0, x1, y1 = box
    st = dict(STYLES[style]) if style else {}
    outline = st.get('outline', outline); ow = st.get('ow', ow); glow = st.get('glow', glow); gr = st.get('gr', gr)
    W, H = x1 - x0, y1 - y0
    chars = parse(s)
    sz = size
    while True:
        f = font(fnt, sz * SS)
        lines = layout(chars, f, W, wrap)
        pitch = (sz * lh + spacing) * SS
        lw = [f.getlength(''.join(c for c, _ in l)) for l in lines]
        tw = max(lw) / SS; th = (sz + (len(lines) - 1) * (sz * lh + spacing))
        if (tw <= W and th <= H) or sz <= minsize: break
        sz -= 1
    ext = ow + bold + (gr or 0) + 4
    pad = ext * SS
    cw, ch = int(max(lw) + 2 * pad), int(th * SS + 2 * pad)
    asc = sz * SS * 0.88   # 全角字の上端から基準線まで
    cols = {}
    def draw_to(mask, sw, dx=0, dy=0, only=None):
        d = ImageDraw.Draw(mask)
        for i, l in enumerate(lines):
            if align == 'center': lx = (max(lw) - lw[i]) / 2
            elif align == 'right': lx = max(lw) - lw[i]
            else: lx = 0
            y = pad + asc + i * pitch + dy
            x = pad + lx + dx
            for c, col in l:
                if only is None or col == only:
                    d.text((x, y), c, font=f, fill=255, anchor='ls', stroke_width=sw)
                x += f.getlength(c)
    m = Image.new('L', (cw, ch)); draw_to(m, bold * SS)
    layer = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
    if glow:
        g = m.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(gr * SS / 2))
        gl = Image.new('RGBA', (cw, ch), glow + (0,)); gl.putalpha(g.point(lambda v: min(255, v * 2)))
        layer = Image.alpha_composite(layer, gl)
    if outline:
        om = Image.new('L', (cw, ch)); draw_to(om, (ow + bold) * SS)
        ol = Image.new('RGBA', (cw, ch), outline + (0,)); ol.putalpha(om); layer = Image.alpha_composite(layer, ol)
    if shadow:
        sm = Image.new('L', (cw, ch)); draw_to(sm, bold * SS, SS * 1.5, SS * 1.5)
        sl = Image.new('RGBA', (cw, ch), shadow + (0,)); sl.putalpha(sm.filter(ImageFilter.GaussianBlur(SS * 0.6)))
        layer = Image.alpha_composite(sl, layer)
    if 'fill' in st:
        gimg = grad(ch, [((pad + th * SS * p) / ch, c) for p, c in st['fill']])
        arr = np.repeat(gimg[:, None, :], cw, axis=1).astype(np.uint8)
        fl = Image.fromarray(arr, 'RGB').convert('RGBA'); fl.putalpha(m)
    else:
        fl = Image.new('RGBA', (cw, ch), tuple(color) + (0,)); fl.putalpha(m)
    layer = Image.alpha_composite(layer, fl)
    for col in {c for l in lines for _, c in l if c}:
        cm = Image.new('L', (cw, ch)); draw_to(cm, bold * SS, only=col)
        cl = Image.new('RGBA', (cw, ch), col + (0,)); cl.putalpha(cm); layer = Image.alpha_composite(layer, cl)
    small = layer.resize((max(1, cw // SS), max(1, ch // SS)), Image.LANCZOS)
    tw2 = max(lw) / SS
    if align == 'center': x = x0 + (W - tw2) / 2
    elif align == 'right': x = x1 - tw2
    else: x = x0
    if valign == 'center': y = y0 + (H - th) / 2
    elif valign == 'bottom': y = y1 - th
    else: y = y0
    x -= ext; y -= ext
    base = im.convert('RGBA')
    tmp = Image.new('RGBA', base.size, (0, 0, 0, 0)); tmp.paste(small, (int(round(x)), int(round(y))))
    return Image.alpha_composite(base, tmp)

def build(name, ops):
    im = Image.open(os.path.join(ROOT, 'work', 'pak', 'gfx', name + '.png')).convert('RGBA')
    for op in ops:
        k = op[0]
        if k == 'clear': im = clear(im, op[1])
        elif k == 'inpaint': im = inpaint(im, op[1], **(op[2] if len(op) > 2 else {}))
        elif k == 'rowfill': im = rowfill(im, op[1], **(op[2] if len(op) > 2 else {}))
        elif k == 'clearif': im = clearif(im, op[1], op[2])
        elif k == 'copy': im = copy(im, op[1], op[2])
        elif k == 'rowtile': im = rowtile(im, op[1], op[2], op[3])
        elif k == 'runfill': im = runfill(im, op[1], **(op[2] if len(op) > 2 else {}))
        elif k == 'text': im = text(im, op[1], op[2], **(op[3] if len(op) > 3 else {}))
        elif k == 'fn': im = op[1](im)
    os.makedirs(OUT, exist_ok=True)
    orig = Image.open(os.path.join(ROOT, 'work', 'pak', 'gfx', name + '.png'))
    if orig.mode == 'RGB': im = im.convert('RGB')
    im.save(os.path.join(OUT, name + '.png'))
    return im

if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(__file__))
    import img_spec; importlib.reload(img_spec)
    names = sys.argv[1:] or list(img_spec.SPEC)
    for n in names:
        build(n, img_spec.SPEC[n]); print('ok', n)
