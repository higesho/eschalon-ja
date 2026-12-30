# 検索式フックのパターンを Steam 版 exe（code セクション、平文）だけから作り、src/sigs.h に書く
#   python tools/mksig.py
# 各パターンは「伏せ字付きバイト列」と「一致位置からの距離」。実行時は DLL が code セクションを検索して位置を得る。
#   伏せる: call/jmp/jcc の rel32、イメージ内を指す 4 バイトの値（アドレス）
import os, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from sigtool import load, EXE

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
secs = load(EXE)
CVA, CODE = secs['code']
LO, HI = 0x400000, 0x700000

def mask_of(lo, hi):
    """CODE[lo:hi] の伏せ字（True=比べる）"""
    m = [True] * (hi - lo)
    def hide(i):
        for k in range(i, i + 4):
            if lo <= k < hi: m[k - lo] = False
    for i in range(lo - 6, hi):
        if i < 0 or i + 5 > len(CODE): continue
        b = CODE[i]
        if b in (0xe8, 0xe9): hide(i + 1)
        if b == 0x0f and i + 6 <= len(CODE) and 0x80 <= CODE[i + 1] <= 0x8f: hide(i + 2)
        if i + 4 <= len(CODE) and LO <= struct.unpack_from('<I', CODE, i)[0] < HI: hide(i)
    return m

def count(lo, hi, m, limit=2):
    pat = CODE[lo:hi]
    # 伏せていない最初の 4 バイト連続を鍵に候補を絞る
    k = next(j for j in range(len(m) - 3) if all(m[j:j + 4]))
    key = pat[k:k + 4]; n = 0; i = CODE.find(key)
    hits = []
    while i >= 0:
        s = i - k
        if s >= 0 and s + len(pat) <= len(CODE) and all(not mm or CODE[s + j] == pat[j] for j, mm in enumerate(m)):
            hits.append(s)
            if len(hits) >= limit: break
        i = CODE.find(key, i + 1)
    return hits

def make(name, va, pres=(0, 8, 16, 24, 32), minpost=16):
    t = va - CVA
    for post in range(minpost, 129, 4):
        for pre in pres:
            lo, hi = t - pre, t + post
            m = mask_of(lo, hi)
            if sum(m) < 8 or not any(all(m[j:j + 4]) for j in range(len(m) - 3)): continue
            h = count(lo, hi, m)
            if h == [lo]:
                s = ' '.join('%02x' % CODE[lo + j] if mm else '??' for j, mm in enumerate(m))
                return (name, s, pre)
    return None

SIGS = [
    # 関数の先頭
    ('DRAWTEXT', 0x4e25f2, (0,)), ('TEXTWIDTH', 0x4e3147, (0,)), ('LOADFONT', 0x4e30cd, (0,)),
    ('READLINE', 0x4cdaa9, (0,)), ('WRITELINE', 0x4cdb75, (0,)), ('READSTR', 0x4cdbf9, (0,)), ('WRITESTR', 0x4cdc41, (0,)),
    ('READSTREAM', 0x4d51f3, (0,), 32), ('LOADTEXT', 0x4d2b8d, (0,)),   # LoadText +0d: call ReadStream2, +17: cmp edi, BBNULL
    ('DIALOG', 0x5537b3, (0,)), ('LINE', 0x4e2422, (0,)),
    # 呼び出し位置（行き先を読む／書き換える）
    ('CALL_FROMSHORTS', 0x4f7f0b, None), ('CALL_CONTAINS', 0x4fd5ad, None), ('SLICEHOT1', 0x5538b1, None),
    ('REPLACESITE', 0x57617d, None),
    # 品物の説明を 1 文字ずつ描く DrawText / TextWidth の呼び出し（戻り先 = 位置 + 5）
    ('TIPDRAW', 0x5534fe, None), ('TIPWIDTH', 0x55351d, None),
    # 効果音の関数の先頭／品名の部分一致で Find を直接呼ぶ所（投げる武器の絵: 直前の cmp eax, 0、頭の防具の絵: 最初の呼び出し、錬金に使える魔油）
    ('PLAYSFX', 0x569460, (0,)), ('FINDGRP1', 0x53ee48, None), ('FINDGRP2', 0x572429, None), ('FINDDEMON', 0x52b5e6, None),
]

def imm_at(va): return struct.unpack_from('<I', CODE, va - CVA)[0]

if __name__ == '__main__':
    out = []
    for e in SIGS:
        name, va, pres = e[:3]; minpost = e[3] if len(e) > 3 else 16
        if isinstance(va, tuple):
            pat = struct.pack('<I', va[1]); i = CODE.find(pat); r = None
            while i >= 0 and not r:
                r = make(name, CVA + i); site = CVA + i; i = CODE.find(pat, i + 1)
            va = site
        else:
            r = make(name, va, pres or (0, 8, 16, 24, 32), minpost)
        if not r: raise SystemExit('not unique: %s %08x' % (name, va))
        n, s, pre = r
        out.append('    { "%s", "%s", %d },   /* Steam %08x */' % (n, s, pre, va))
        print('%-16s pre=%2d len=%d' % (n, pre, len(s.split())))
    hdr = ('/* 検索式フックのパターン（tools/mksig.py が Steam 版 1.05 の book_2.exe の code セクションから作る。手で直さない）\n'
           '   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離 */\n'
           'typedef struct { const char *name, *pat; int off; } Sig;\n'
           'static const Sig g_sigs[] = {\n' + '\n'.join(out) + '\n};\n'
           'enum { ' + ', '.join('S_' + e[0] for e in SIGS) + ', S_COUNT };\n')
    open(os.path.join(ROOT, 'src', 'sigs.h'), 'w', encoding='utf-8', newline='\r\n').write(hdr)
    print('src/sigs.h')
