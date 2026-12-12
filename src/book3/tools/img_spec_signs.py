# 道しるべ・看板（木に彫った字 / 暗い板に黄色の字）。消す処理を全部先に、書く処理を後に並べる
def T(s, box, **k): return ('text', s, box, k)
def IP(box, **k): return ('inpaint', box, k)

RS = dict(fnt='klee', size=40, color=(52, 45, 36), shadow=(215, 200, 170), bold=1)
YS = dict(fnt='klee', size=32, color=(240, 212, 40), outline=(60, 38, 0), ow=1, shadow=(20, 12, 0), bold=1)

def sign(lines, base=RS, thr=118, mode='lohi', mx=6, my=4, radius=6, lo=118, hi=205):
    """lines: [(box, 文字, {追加の書式}), ...]  box は文字を書く範囲。消す範囲は box を mx/my だけ広げる"""
    ops = []
    for box, s, k in lines:
        x0, y0, x1, y1 = box
        if s is None: continue
        b = (x0 - mx, y0 - my, x1 + mx, y1 + my)
        if mode == 'run': ops.append(('runfill', b, dict(lo=lo, hi=hi, grow=2)))
        else: ops.append(IP(b, thr=thr, grow=2, radius=radius, mode=mode))
    for box, s, k in lines:
        if s: ops.append(T(s, box, **dict(base, **k)))
    return ops

def L(box, s, **k): return (box, s, k)

SPEC = {}
AB = [L((70, 36, 410, 80), 'ムーンライズ'), L((70, 98, 410, 142), 'バアシルト砂丘'), L((70, 160, 410, 204), 'ロックハンマー')]
SPEC['roadsign4950a'] = sign(AB)
SPEC['roadsign4950b'] = sign(AB)
SPEC['roadsign4950c'] = sign([L((50, 36, 410, 72), 'バアシルト砂丘', size=36), L((25, 74, 410, 100), '（ムーンライズ南回り）', size=22),
                              L((90, 116, 410, 156), 'ロックハンマー', size=36), L((60, 166, 410, 208), 'マークランド門', size=36)])
SPEC['roadsign_rockhammer_1'] = sign([L((60, 36, 410, 80), 'バアシルト砂丘'), L((60, 98, 410, 142), 'ムーンライズ'), L((60, 158, 410, 206), 'マクロス岬')])
SPEC['roadsign_rockhammer_3'] = sign([L((40, 30, 408, 74), 'マクロス岬'), L((60, 86, 408, 128), 'ロックハンマー'),
                                      L((60, 138, 408, 178), 'ムーンライズ', size=36), L((60, 180, 408, 204), '（南回り）', size=22)])
SPEC['roadsign_rockhammer_mine_1'] = sign([L((150, 34, 410, 78), '西出口'), L((80, 98, 410, 142), 'ウインチ室'),
                                           L((22, 162, 410, 204), '現場監督室')])
SPEC['roadsign_rockhammer_mine_2'] = sign([L((130, 32, 410, 70), '南出口', size=36), L((120, 72, 410, 100), '（マークランド方面）', size=22),
                                           L((100, 114, 410, 156), '第二層への通路', size=36), L((130, 166, 410, 208), '食堂')])

LT = dict(align='left', size=24)
SPEC['roadsign_macross'] = sign([
    L((140, 26, 380, 54), 'ようこそ', size=26), L((60, 58, 470, 102), 'マクロス岬へ', size=42),
    L((28, 112, 425, 152), '荷積み・荷降ろし', size=32), L((40, 158, 480, 188), '本土行きの渡し船', size=26),
    L((40, 188, 480, 218), '毎月運航！', size=26),
    L((25, 252, 432, 290), '：シャドウベイン峠：', size=30),
    L((20, 292, 482, 322), '＞ ムーンライズ（近道）', **LT), L((20, 322, 482, 352), '＞ ファンダガンほか', **LT),
    L((20, 352, 482, 382), '　 北へ向かう道すべて', **LT),
    L((90, 400, 420, 440), '：エメット峠：', size=30),
    L((20, 440, 482, 468), '＞ ロックハンマー鉱山', **LT), L((20, 470, 482, 498), '＞ ムーンライズ（遠回り）', **LT),
    L((20, 500, 482, 528), '＞ マークランドほか', **LT), L((20, 530, 482, 560), '　 南と西へ向かう道すべて', **LT),
]) + [T('危険！', (360, 318, 490, 352), fnt='klee', size=26, color=(120, 20, 20), shadow=(215, 200, 170))]

# 縦書きの道しるべ（苔むした板）。長音は縦棒に
def V(s): return '\n'.join(s.replace('ー', '｜'))
SPEC['roadsign_riveroak_1'] = sign([L((160, 160, 206, 410), V('ムーンライズ'), size=34, lh=1.0, spacing=0),
                                    L((100, 50, 146, 405), V('マクロス岬'), size=40, lh=1.15, spacing=0),
                                    L((36, 100, 82, 410), V('ロックハンマー'), size=34, lh=1.0, spacing=0)], thr=95, mode='dark', mx=4, my=6)

# 暗い板に黄色の字
SPEC['roadsign_rockhammer_2'] = sign([L((30, 76, 470, 126), 'ロックハンマー', size=46), L((140, 128, 360, 182), '鉱山', size=50)],
                                     base=YS, thr=60, mode='ydark', mx=6, my=4)
SPEC['guard_sign'] = sign([L((60, 44, 446, 112), '注意！', size=60), L((70, 118, 436, 170), '番犬がいます', size=38),
                           L((60, 180, 446, 292), '犬に匂いを覚えさせて\nいない者は\n立ち入るな！', size=27, lh=1.15)],
                          base=YS, thr=60, mode='ydark', mx=8, my=4)
SPEC['moonrise_sign1'] = sign([L((148, 50, 440, 88), '旧ムーンライズ', align='left'), L((148, 97, 455, 135), '新ムーンライズ', align='left'),
                               L((148, 145, 420, 188), 'アトロックス・ディープ', align='left', size=30),
                               L((148, 198, 420, 274), 'ギルデッドムーン\nの保管庫', align='left', size=30, lh=1.1)],
                              base=YS, thr=60, mode='ydark', mx=4, my=4)
