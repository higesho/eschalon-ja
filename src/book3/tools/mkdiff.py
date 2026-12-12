# 日本語の画像 work/gfx_jp/*.png と原画 work/pak/gfx/*.png の XOR 差分を作る
#   → test/Eschalon_JP/gfx/ と dist/Eschalon_JP/gfx/（DLL が gfx.pak の原画にかけて使う。配布物に原画は入らない）
import os
from PIL import Image
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'work', 'gfx_jp')
ORG = os.path.join(ROOT, 'work', 'pak', 'gfx')
for f in sorted(os.listdir(SRC)):
    a = Image.open(os.path.join(SRC, f))
    b = Image.open(os.path.join(ORG, f))
    mode = 'RGB' if b.mode == 'RGB' else 'RGBA'
    a = a.convert(mode); b = b.convert(mode)
    assert a.size == b.size, f
    x = np.bitwise_xor(np.asarray(a), np.asarray(b))
    im = Image.fromarray(x, mode)
    for k in ('test', 'dist'):
        od = os.path.join(ROOT, k, 'Eschalon_JP', 'gfx')
        os.makedirs(od, exist_ok=True)
        im.save(os.path.join(od, f), optimize=True)
    print(f, mode, a.size)
