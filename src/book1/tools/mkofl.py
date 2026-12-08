# 配布用 OFL.txt を作る: python tools/mkofl.py 出力パス
import os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
head = """Copyright 2022 The BIZ UDGothic Project Authors (https://github.com/googlefonts/morisawa-biz-ud-gothic)
  BIZ UDPGothic Regular -> Eschalon_JP\\font_main.ttf / 日本語の画像の文字
Copyright 2020 The Klee Project Authors (https://github.com/fontworks-fonts/Klee)
  Klee One SemiBold -> Eschalon_JP\\font_title.ttf（上下の余白の値だけ変更）/ 日本語の画像の文字

This Font Software is licensed under the SIL Open Font License,
Version 1.1.

This license is copied below, and is also available with a FAQ at:
http://scripts.sil.org/OFL

"""
body = open(os.path.join(ROOT, 'work', 'ofl_body.txt'), encoding='utf-8').read().replace('\r\n', '\n')
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'work', 'OFL.txt')
open(out, 'w', encoding='utf-8', newline='\r\n').write(head + body)
print('ok', out)
