# 配布フォントを作る: python tools/mkfonts.py [出力フォルダ]
#   font_main.ttf  = BIZ UDPGothic Regular（そのまま）
#   font_title.ttf = Klee One SemiBold（上下の余白を 0.88em / 0.12em に詰める。原作の見出しフォントは上下が狭い）
import os, sys, shutil
from fontTools.ttLib import TTFont
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'test', 'Eschalon_JP')
shutil.copy(os.path.join(ROOT, 'work', 'fonts', 'BIZUDPGothic-Regular.ttf'), os.path.join(out, 'font_main.ttf'))
t = TTFont(os.path.join(ROOT, 'work', 'fonts', 'KleeOne-SemiBold.ttf'))
em = t['head'].unitsPerEm; a, d = round(em * 0.88), round(em * 0.12)
t['hhea'].ascent, t['hhea'].descent, t['hhea'].lineGap = a, -d, 0
o = t['OS/2']; o.sTypoAscender, o.sTypoDescender, o.sTypoLineGap, o.usWinAscent, o.usWinDescent = a, -d, 0, a, d
t.save(os.path.join(out, 'font_title.ttf'))
print('ok', out)
