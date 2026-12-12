# 文字入り画像の日本語化仕様（tools/imgjp.py が読む）  Eschalon: Book III
# op: ('clear',box) ('inpaint',box,{thr,grow,radius,mode}) ('clearif',box,keep) ('rowfill',box) ('text',str,box,{...}) ('fn',f)
import os as _os
from PIL import Image as _I
WHITE = (255, 255, 255)
_PAK = _os.path.join(_os.path.dirname(__file__), '..', 'work', 'pak', 'gfx')
def _size(n): return _I.open(_os.path.join(_PAK, n + '.png')).size

def T(s, box, **k): return ('text', s, box, k)
def IP(box, **k): return ('inpaint', box, k)
def CL(box): return ('clear', box)
def V(s): return '\n'.join(s)   # 縦書き

SPEC = {}

# ---- メインメニュー（48px × 10 行: 0-4 通常=木に彫った字, 5-9 強調）----
MM = ['新たな冒険', '冒険を再開', '製品登録', 'クレジット', '終了']
SPEC['mainmenu'] = [CL((0, 0, 384, 480))] + [
    T(MM[i % 5], (6, 48 * i + 5, 380, 48 * i + 43), fnt='klee', size=32, bold=1 if i < 5 else 0, align='left', style='amber' if i >= 5 else 'carve')
    for i in range(10)]

# ---- ゲーム中メニュー（48px × 10 行）----
OM = ['オプション', 'セーブ', 'ロード', 'メインメニュー', '戻る']
SPEC['optionstext'] = [CL((0, 0, 260, 480))] + [
    T(OM[i % 5], (4, 48 * i + 6, 256, 48 * i + 42), fnt='klee', size=28, bold=1 if i < 5 else 0, style='amber' if i >= 5 else 'carve')
    for i in range(10)]

# ---- クエスト日誌の見出し ----
SPEC['journalheader'] = [CL((0, 0, 226, 37)), T('クエスト日誌', (4, 2, 222, 35), fnt='klee', size=26, color=(32, 32, 32))]
SPEC['journalheader_inactive'] = [CL((0, 0, 226, 37)), T('終わったクエスト', (4, 2, 222, 35), fnt='klee', size=24, color=(32, 32, 32))]

# ---- 麻痺・朦朧 ----
WARN = dict(fnt='gothb', size=15, color=(235, 215, 165), outline=(30, 8, 8), ow=1)
SPEC['warning_paralyzed'] = [IP((5, 4, 450, 31), thr=45, grow=1, radius=4),
                             T('{#ffd23c:麻痺}している！ {#ffd23c:スペース}キーでラウンドを進める…', (10, 5, 445, 30), **WARN)]
SPEC['warning_stunned'] = [IP((5, 4, 450, 31), thr=45, grow=1, radius=4),
                           T('{#ffd23c:朦朧}としている！ {#ffd23c:スペース}キーでラウンドを進める…', (10, 5, 445, 30), **WARN)]

# ---- セーブ/ロード ----
ORG = '{#ffb428:%s}'
RED = '{#ff4040:%s}'
SL = dict(fnt='gothb', size=15, color=(240, 240, 240), outline=(0, 0, 0), ow=1)
BIG = dict(fnt='klee', size=40, style='gold')
SPEC['save_dialog'] = [
    IP((50, 16, 456, 80), thr=60, grow=2, radius=4),
    T(ORG % '空き' + 'の枠を' + ORG % '左クリック' + 'で新しく保存', (50, 17, 456, 37), **SL),
    T('保存済みの冒険を' + ORG % '右クリック' + 'で' + RED % '削除', (50, 40, 456, 60), **SL),
    T(ORG % 'ESC' + 'でキャンセル', (50, 61, 456, 80), **SL),
    IP((24, 92, 142, 140), thr=50, grow=2, radius=4), T('セーブ', (18, 96, 150, 138), **BIG),
]
SPEC['load_dialog'] = [
    IP((120, 27, 390, 71), thr=60, grow=2, radius=4),
    T('ロードする冒険を選ぶ', (110, 28, 400, 48), **SL),
    T('または' + RED % 'ESC' + 'でキャンセル', (110, 50, 400, 70), **SL),
    IP((24, 87, 146, 136), thr=50, grow=2, radius=4), T('ロード', (18, 92, 150, 134), **BIG),
]

# ---- 画面右の情報欄 ----
GL = dict(fnt='klee', size=17, color=(238, 222, 196), outline=(22, 16, 10), ow=2)
SPEC['gui'] = [op for s, box in [('HP', (737, 426, 844, 443)), ('MP', (877, 426, 1003, 443)), ('重量', (722, 497, 854, 515)),
                                  ('経験値', (883, 497, 997, 515)), ('空腹', (747, 567, 831, 584)), ('渇き', (905, 567, 974, 584))]
               for op in (IP((box[0] - 3, box[1] - 2, box[2] + 3, box[3] + 2), thr=45, grow=2, radius=3), T(s, box, **GL))]

# ---- 能力値ウインドウ ----
ATT = ['筋力', '器用さ', '耐久力', '敏捷さ', '知力', '判断力', '感知力', '集中力']
SW = [IP((30, 66, 171, 226), thr=60, grow=2, radius=3)]
for i, s in enumerate(ATT):
    y = 69 + 20 * i
    SW.append(T(s, (40, y - 2, 168, y + 17), fnt='klee', size=17, color=(240, 240, 240), outline=(30, 30, 30), ow=1,
                shadow=(0, 0, 0), align='right'))
VT = dict(fnt='klee', size=16, color=(95, 82, 45), lh=1.0, spacing=1)
SW += [IP((229, 96, 251, 199), thr=40, grow=2, radius=3), T(V('能力値'), (229, 110, 251, 186), **VT),
       IP((229, 392, 251, 448), thr=40, grow=2, radius=3), T(V('技能'), (229, 404, 251, 438), **VT)]
HD = dict(fnt='klee', size=13, color=(95, 82, 45))
SW += [IP((48, 241, 124, 254), thr=40, grow=1, radius=3), T('戦闘', (48, 240, 124, 255), **HD),
       IP((179, 241, 256, 254), thr=40, grow=1, radius=3), T('抵抗', (179, 240, 256, 255), **HD)]
LBL = dict(fnt='gothb', size=12, outline=(235, 228, 205), ow=1, align='right')
for i, (s, col) in enumerate([('命中力', (110, 30, 30)), ('最大ダメージ', (110, 30, 30)), ('防御値', (40, 40, 40)), ('ダメージ軽減', (40, 40, 40))]):
    y = 259 + 18 * i
    SW += [IP((8, y - 1, 100, y + 12), thr=50, grow=1, radius=3), T(s, (6, y - 1, 99, y + 13), color=col, **LBL)]
for i, (s, col) in enumerate([('元素', (100, 30, 20)), ('毒素', (20, 100, 30)), ('魔術', (30, 30, 150)), ('病気', (110, 30, 120))]):
    y = 259 + 18 * i
    SW += [IP((168, y - 1, 226, y + 12), thr=50, grow=1, radius=3), T(s, (168, y - 1, 225, y + 13), color=col, **LBL)]
SPEC['stats_window'] = SW

# ---- 呪文日誌（左: 日誌 / 右: 呪文の割り当て）----
BLUE = '{#64b4ff:%s}'
LAV = dict(fnt='klee', size=14, color=(175, 185, 235), outline=(15, 15, 30), ow=1)
SPEC['spell_tablet'] = [
    IP((40, 8, 266, 37), thr=50, grow=2, radius=4), T('呪文日誌', (40, 8, 266, 37), fnt='klee', size=26, style='gold'),
    IP((44, 53, 130, 69), thr=50, grow=1, radius=3, mode='yellow'), T('元素魔術', (44, 52, 132, 70), fnt='klee', size=17, style='gold_s'),
    IP((193, 53, 282, 69), thr=50, grow=1, radius=3, mode='yellow'), T('神聖魔術', (193, 52, 284, 70), fnt='klee', size=17, style='gold_s'),
    IP((18, 85, 105, 98), thr=50, grow=1, radius=3), T('呪文名', (18, 84, 105, 98), align='left', **LAV),
    IP((192, 85, 274, 98), thr=50, grow=1, radius=3), T('消費マナ', (192, 84, 274, 98), align='right', **LAV),
    IP((40, 246, 256, 262), thr=50, grow=1, radius=3), T('.: 唱える強さを選ぶ :.', (40, 246, 256, 262), **LAV),
    IP((26, 324, 274, 349), thr=50, grow=2, radius=4), T('クリックで呪文を唱える', (26, 323, 274, 349), fnt='klee', size=22, style='gold'),
    IP((326, 26, 512, 45), thr=50, grow=2, radius=4), T('呪文の割り当て', (326, 25, 512, 45), fnt='klee', size=18, style='gold_s'),
    IP((316, 274, 526, 341), thr=60, grow=1, radius=3),
    T(BLUE % '数字キー' + 'を押すとその呪文を割り当てる。\n' + BLUE % '「クリックで呪文を唱える」' + 'を押すと\nすぐに唱える。',
      (316, 276, 526, 340), fnt='gothb', size=12, color=(235, 215, 140), outline=(20, 18, 12), ow=1, lh=1.25),
]

# ---- 調合 ----
MX = dict(fnt='gothb', size=11, color=WHITE, outline=(0, 0, 0), ow=1)
SPEC['mixer'] = [
    IP((70, 24, 109, 37), thr=45, grow=1), T('容器', (66, 24, 113, 37), **MX),
    IP((24, 149, 82, 164), thr=45, grow=1), T('材料', (24, 150, 82, 163), **MX),
    IP((97, 149, 155, 164), thr=45, grow=1), T('材料', (97, 150, 155, 163), **MX),
    IP((60, 175, 113, 198), thr=45, grow=2), T('調合', (58, 176, 115, 197), fnt='klee', size=17, style='gold_s'),
    IP((185, 54, 214, 168), thr=45, grow=2, radius=4), T(V('調合法'), (185, 70, 214, 152), fnt='klee', size=20, style='gold_s', lh=1.0, spacing=2),
]

# ---- 装備（人形）----
PDL = [('矢筒', (41, 36, 92, 87)), ('兜', (107, 36, 158, 87)), ('外套', (177, 62, 228, 113)), ('首飾り', (41, 102, 92, 153)),
       ('胴', (107, 132, 158, 183)), ('主武器', (25, 204, 76, 255)), ('ベルト', (107, 191, 158, 242)), ('籠手', (192, 204, 243, 255)),
       ('脚', (107, 250, 158, 301)), ('指輪', (24, 270, 75, 321)), ('指輪', (191, 270, 242, 321)), ('盾', (192, 335, 243, 386)),
       ('足', (107, 386, 158, 437))]
PD = []
for s, (x0, y0, x1, y1) in PDL:
    PD += [IP((x0 + 3, y0 + 3, x1 + 1, y1 - 3), thr=115, grow=2, mode='bright', radius=2),
           T(s, (x0 + 3, y0 + 4, x1 - 3, y1 - 4), fnt='goth', size=13, color=(230, 225, 215), shadow=(0, 0, 0))]
PD += [IP((15, 450, 86, 485), thr=95, grow=2, mode='bright', radius=5),
       T('装備の\n組み合わせ1', (12, 451, 89, 484), fnt='gothb', size=12, color=(235, 232, 225), shadow=(0, 0, 0), lh=1.15),
       IP((182, 450, 253, 485), thr=95, grow=2, mode='bright', radius=5),
       T('装備の\n組み合わせ2', (179, 451, 256, 484), fnt='gothb', size=12, color=(235, 232, 225), shadow=(0, 0, 0), lh=1.15)]
SPEC['paperdoll'] = PD

# ---- 呪文日誌の系統タブ ----
SPEC['sp_journal_buttons'] = []
for y in (12, 54):
    for x0, x1, s in [(44, 132, '元素魔術'), (191, 284, '神聖魔術')]:
        SPEC['sp_journal_buttons'] += [IP((x0, y, x1, y + 17), thr=50, grow=1, radius=3, mode='yellow'),
                                       T(s, (x0, y - 1, x1, y + 18), fnt='klee', size=17, style='gold_s')]

# ---- キャラクター作成 ----
CT = [['男性', '女性'],
      ['ノーランダー', 'バレア人', 'エマユ人', 'セリッシュ', 'ケシア人'],
      ['無神論', 'ドルイド信仰', '善徳', '邪道', '不可知論'],
      ['戦士', '盗賊', '魔術師', '癒し手', 'レンジャー']]
SPEC['ched_top_b3'] = [CL((0, 0, 395, 95))] + [
    T(s, (cx - 50, 19.75 * r, cx + 50, 19.75 * r + 16), fnt='goth', size=14, color=(240, 240, 240), shadow=(0, 0, 0))
    for c, cx in enumerate([28, 133, 240, 346]) for r, s in enumerate(CT[c])]

SKY = '{#64b4ff:%s}'
HM = dict(fnt='klee', size=25, style='gold')
SPEC['chared_help_msg'] = [CL((0, 0, 800, 108)),
                           T(SKY % 'F7' + 'キーで作成のヘルプを表示／非表示', (10, 2, 790, 34), **HM),
                           T(SKY % 'ESC' + 'キーで取り消してメインメニューに戻る', (10, 38, 790, 70), **HM),
                           T(SKY % 'F1' + '～' + SKY % 'F5' + 'キーで用意されたキャラクターを読み込む', (10, 73, 790, 105), **HM)]

GOLD = dict(fnt='klee', size=15, style='gold_s')
def gl(s, box, **k):
    x0, y0, x1, y1 = box
    return [IP((x0 - 2, y0 - 2, x1 + 2, y1 + 2), thr=60, grow=2, radius=3, mode='yellow'), T(s, box, **dict(GOLD, **k))]
# Book III: 1024x768 の中に 800x600 の枠（112,84〜912,684）
CRM = dict(fnt='klee', size=16, color=(246, 234, 178), outline=(28, 22, 10), ow=1)
def gc(s, box, **k):
    x0, y0, x1, y1 = box
    return [IP((x0 - 2, y0 - 2, x1 + 2, y1 + 2), thr=60, grow=2, radius=3, mode='yellow'), T(s, box, **dict(CRM, **k))]
def cl(s, box, col, **k):
    x0, y0, x1, y1 = box
    return [IP((x0 - 2, y0 - 2, x1 + 2, y1 + 2), thr=55, grow=2, radius=3),
            T(s, box, **dict(dict(fnt='klee', size=18, color=col, outline=(10, 10, 10), ow=1), **k))]
CE = (gc('名前:', (130, 107, 195, 126), size=19, align='right') +
      gc('ダイスを押して', (780, 103, 886, 122), size=15) + gc('振り直す', (780, 126, 886, 145), size=16) +
      gc('能力値', (702, 150, 886, 170), size=20) +
      cl('性別', (141, 152, 220, 174), (245, 55, 50), size=20) + cl('出自', (250, 152, 319, 174), (90, 160, 255), size=20) +
      cl('信条', (355, 152, 418, 174), (50, 230, 90), size=20) + cl('職業', (467, 152, 527, 174), (245, 170, 35), size=20) +
      gc('肖像', (576, 166, 652, 184), size=16) + gc('称号:', (120, 301, 172, 319), align='right') +
      gc('付与\n技能:', (309, 294, 376, 325), size=13, lh=1.05, align='right') +
      gc('習得できる技能', (157, 345, 312, 362), size=18) + gc('習得した技能', (449, 345, 580, 362), size=18) +
      gc('使える\n技能\nポイント', (343, 401, 418, 447), size=14, lh=1.0) +
      gc('使える\n能力値\nポイント', (711, 407, 809, 460), size=15, lh=1.0) +
      gc('ここをクリックして', (679, 486, 841, 502), size=14) + gc('キャラクター作成を終える', (672, 503, 848, 521), size=15))
CE += [IP((582, 279, 647, 296), thr=55, grow=2, radius=3, mode='yellow'), T('カスタム', (580, 278, 650, 297), **dict(CRM, size=15))]
for i, s in enumerate(['筋力', '器用さ', '耐久力', '敏捷さ', '知力', '判断力', '感知力', '集中力']):
    y = 187 + 26 * i
    CE += [IP((680, y - 2, 823, y + 16), thr=140, grow=2, radius=3, mode='bright'),
           T(s, (680, y - 2, 821, y + 16), fnt='klee', size=17, color=(235, 235, 235), shadow=(0, 0, 0), align='right')]
SPEC['ch_ed_b3'] = CE

def no_white(r, g, b, a):
    return (r > g + 70) & (r > b + 70)
HP = dict(fnt='goth', size=12, color=(250, 250, 250), shadow=(0, 0, 0), wrap=True, lh=1.1, spacing=1)
GN = '{#40ff40:%s}'
CY = '{#40e0ff:%s}'
HELP = [
    ((641, 24, 827, 60), GN % '1.' + ' 満足のいく値が出るまで、能力値のダイスを振り直します。'),
    ((930, 344, 1007, 450), GN % '2.' + ' 能力値ポイントを、好きな能力値に振り分けます。'),
    ((20, 175, 94, 278), GN % '3.' + ' 出自・信条・職業を選び、肖像を選びます。'),
    ((10, 446, 105, 638), GN % '4.' + ' 習得可能な技能から、身につける技能を選びます。\n\n新しい技能の習得には' + CY % '技能ポイント3' +
     '、習得済みの技能を次の段階に上げるには' + CY % '技能ポイント1' + 'が必要です。'),
    ((156, 35, 378, 63), GN % '5.' + ' ここにキャラクターの名前を入力します。'),
    ((930, 518, 998, 592), GN % '6.' + ' 終わったら終了をクリックします。'),
]
SPEC['chared_help'] = [op for box, s in HELP for op in (('clearif', box, no_white), T(s, (box[0] + 4, box[1] + 4, box[2] - 4, box[3] - 4), **HP))]

# ---- ゲームルール ----
RW = dict(fnt='klee', size=17, color=(235, 235, 225), shadow=(0, 0, 0), align='left')
SPEC['game_rules_top'] = [
    IP((215, 76, 800, 166), thr=45, grow=2, radius=4),
    T('Eschalon: Book III ゲームルール', (215, 78, 800, 114), fnt='klee', size=32, style='gold'),
    T('冒険を左右するルールを選んで、\nロールプレイの体験を自分好みに設定する：', (215, 120, 800, 164), fnt='klee', size=17, style='gold_s', lh=1.1),
    IP((160, 210, 930, 440), thr=45, grow=2, radius=4),
    T('生き延びるには食料と水が必要になる。', (166, 213, 900, 235), **RW),
    T('装備は使うにつれて自然に劣化する。', (166, 263, 900, 285), **RW),
    T('病気・呪い・毒・重傷のときや、近くに敵がいるときは、\nゲームの{#ffd23c:セーブもロードも}できない。', (166, 312, 900, 362), lh=1.2, **RW),
    T('錠開け・罠の解除・品物の作成などのランダムな処理が\n決まった乱数の種を使い、常に同じ結果になる。', (166, 387, 900, 437), lh=1.2, **RW),
    IP((786, 537, 902, 575), thr=45, grow=2, radius=3),
    T('ここをクリックして', (782, 538, 906, 552), fnt='klee', size=12, style='gold_s'),
    T('次へ進む', (782, 553, 906, 575), fnt='klee', size=18, style='gold_s'),
    IP((405, 656, 632, 720), thr=45, grow=2, radius=3),
    T('ここをクリックすると', (410, 659, 616, 675), fnt='klee', size=13, color=(235, 235, 225), shadow=(0, 0, 0)),
    T('Eschalon: Book III', (410, 676, 616, 696), fnt='klee', size=16, color=(225, 140, 60), shadow=(0, 0, 0)),
    T('標準の「ハウスルール」に設定', (410, 697, 616, 716), fnt='klee', size=13, color=(235, 235, 225), shadow=(0, 0, 0)),
]

# ---- ゲーム統計（Book III: 710x560）----
STAT = ['ゲーム内で過ごした実時間：', 'プレイしたターン数：', 'ゲーム世界の経過時間：', '一撃で与えた最大の物理ダメージ：', '倒した敵の総数：',
        '弓で倒した数：', '魔術で倒した数：', '落とし格子で倒した数：', '開けた最も難しい錠：', '解除した最も難しい罠：', '達成したクエストの数：',
        '見つけた隠し場所：']
CHAL = ['真の盗賊', '真の魔術師', '真の戦士', '真のレンジャー', '真の癒し手', '旅の達人', '触れえぬ者', '錬金術師', '無垢なる者', '富める領主',
        '地獄の使者', '平和主義者', '万能の人']
GS = dict(fnt='goth', size=14, color=(225, 215, 180), shadow=(0, 0, 0), align='right')
GH = dict(fnt='gothb', size=14, color=(255, 190, 40), outline=(30, 20, 0), ow=1)
G = [IP((30, 31, 376, 260), thr=45, grow=2, radius=3), IP((200, 297, 376, 545), thr=45, grow=2, radius=3),
     IP((280, 9, 416, 26), thr=45, grow=2, radius=3), T('ゲーム統計', (250, 8, 446, 27), **GH),
     IP((196, 271, 504, 288), thr=45, grow=2, radius=3),
     T('挑戦 {#ffd890:（選んでクリックすると説明を表示）}', (180, 270, 520, 289), **GH)]
G += [T(s, (20, 32 + 19 * i, 374, 50 + 19 * i), **GS) for i, s in enumerate(STAT)]
G += [T(s + '：', (180, 298 + 19 * i, 374, 316 + 19 * i), **GS) for i, s in enumerate(CHAL)]
G += [IP((582, 478, 670, 528), thr=45, grow=2, radius=3),
      T('ESC か統計\nアイコンを\nクリックで閉じる', (578, 478, 674, 528), fnt='gothb', size=11, color=(255, 190, 40), lh=1.1)]
SPEC['gamestats'] = G

# ---- 最終得点（Book III）----
FB = dict(fnt='goth', size=14, color=(250, 240, 220), outline=(60, 30, 5), ow=1, align='right')
F = [IP((335, 48, 712, 86), thr=45, grow=2, radius=4),
     T('おめでとう', (335, 46, 712, 88), fnt='klee', size=34, color=(250, 250, 245), outline=(30, 25, 20), ow=2, shadow=(0, 0, 0)),
     IP((250, 150, 792, 200), thr=45, grow=2, radius=3),
     T('{#f0d860:Eschalon: Book III} のメインクエストを達成した。', (240, 150, 800, 174), fnt='klee', size=20, color=(245, 240, 230), shadow=(0, 0, 0)),
     T('最終得点は次のとおり：', (240, 176, 800, 200), fnt='klee', size=20, color=(245, 240, 230), shadow=(0, 0, 0)),
     IP((60, 610, 432, 752), thr=45, grow=2, radius=3), IP((530, 610, 760, 752), thr=45, grow=2, radius=3)]
FLEFT = ['ゲーム内で過ごした実時間：', 'プレイしたターン数：', 'ゲーム世界の経過時間：', '一撃で与えた最大の物理ダメージ：', '倒した敵の総数：', '弓で倒した数：']
FRIGHT = ['魔術で倒した数：', '落とし格子で倒した数：', '開けた最も難しい錠：', '解除した最も難しい罠：', '達成したクエストの数：', '見つけた隠し場所の総数：']
for i in range(6):
    y = 611 + 24 * i
    F += [T(FLEFT[i], (40, y, 428, y + 19), **FB), T(FRIGHT[i], (500, y, 756, y + 19), **FB)]
SPEC['final_score'] = F

# ---- 状態アイコン（32px × 8 × 8）----
W_, G_, R_, Y_, O_, RR = (250, 250, 250), (70, 235, 70), (255, 80, 40), (255, 235, 40), (255, 165, 30), (240, 40, 40)
SI = [
    [None, ('カメ\nレオン', W_), ('呪い\n防護', W_), ('絡み\nつき', W_), ('麻痺', W_), ('毒', G_), ('恐怖', W_), ('朦朧', W_)],
    [('転倒', W_), ('濃密\n光輪', W_), ('魔力\n付与', W_), ('猫の目', W_), ('墓の\n炎', W_), ('祝福', W_), ('加速', W_), ('オーガ\nの力', W_)],
    [('透明', W_), ('革膚', W_), ('身軽', W_), ('地図\n開示', W_), ('石膚', W_), ('鋭敏', W_), ('武器\n点火', W_), ('元素\n防護', W_)],
    [('捕食者\nの視覚', W_), ('マナ\n強化', W_), ('大守護', W_), ('導きの\n光', W_), ('盲目', W_), None, None, None],
    [('左腕\n骨折', R_), ('右腕\n骨折', R_), ('脳震盪', R_), ('飢餓', R_), ('脱水', R_), ('呪い', R_), ('条虫', G_), ('死人の\n渇き', G_)],
    [('血沸き\n熱', G_), ('脳カビ\n病', G_), ('よろめ\nき病', G_), ('武器\n未熟', Y_), ('軽鎧\n未熟', Y_), ('重鎧\n未熟', Y_), ('盾\n未熟', Y_), ('重荷', O_)],
    [('重量\n超過', RR), ('影隠れ', W_), ('無音', W_), ('特技\n壊滅', W_), ('特技\n大薙ぎ', W_), ('特技\n憤怒', W_), ('特技\n集中', W_), ('特技\n返し', W_)],
    [('特技\n連射', W_), ('特技\n二連', W_), None, None, None, None, None, None],
]
SIC = []
for r, row in enumerate(SI):
    for c, e in enumerate(row):
        if not e: continue
        s, col = e; x, y = 32 * c, 32 * r
        SIC += [IP((x + 1, y + 1, x + 31, y + 31), thr=110, grow=1, radius=2),
                T(s, (x + 1, y + 2, x + 31, y + 30), fnt='gothb', size=10, color=col, outline=(0, 0, 0), ow=1, lh=1.0, spacing=1, minsize=7)]
SPEC['status_icons'] = SIC
SPEC['rules_standin'] = SPEC['game_rules_top'] + [
    IP((360, 524, 670, 596), thr=60, grow=2, radius=4),
    T('ハードコア', (330, 525, 700, 557), fnt='klee', size=28, color=(220, 30, 30), outline=(40, 0, 0), ow=1),
    T('最終ランキングに +20% のボーナス', (330, 558, 700, 576), fnt='gothb', size=14, color=(245, 245, 240), outline=(30, 25, 20), ow=1),
    T('生成される品物の質が +10% 向上', (330, 576, 700, 594), fnt='gothb', size=14, color=(245, 245, 240), outline=(30, 25, 20), ow=1),
]

# ---- 死亡（4 は Book II と同じ文、6 は石化）----
DT = dict(fnt='klee', size=14, color=(240, 240, 240), shadow=(0, 0, 0), lh=1.25)
TITLE = dict(fnt='klee', size=18, color=(190, 130, 40), shadow=(0, 0, 0))
DEATH = {
    'deathtext4': ('力尽きた……', '地に倒れた瞬間、自らの本質が肉体という殻から引き剥がされる。\n気がつくと永遠の断崖に立っており、眼下の深淵からは意味をなさない叫びが響いてくる。\n笑みを浮かべながら、黒い裂け目へと落ちていく。'),
    'deathtext6': ('石と化した……', '妙な最期だった。思っていたほど痛くはなかった。\n'
                   '体の芯から冷たさが広がり、またたく間に外へ伝わって、体を石に変えていった。胸が凍りつき、心臓が止まり、口が固まった。'
                   '最後に変わったのは目で、そして闇が訪れた。\n'
                   '思いもよらなかったのは、その後に来た恐怖だった。心は死ななかったのだ。'
                   'そして今、石の牢獄の中で、時の終わりまで自分の思いだけを抱えている。'),
}
for n, (t, s) in DEATH.items():
    w, h = _size(n)
    SPEC[n] = [CL((0, 0, w, h)), T(t, (0, 0, w, 19), **TITLE), T(s, (6, 21, w - 6, h - 1), wrap=True, **DT)]

from img_spec_story import SPEC as _STORY
SPEC.update(_STORY)
from img_spec_signs import SPEC as _SIGNS
SPEC.update(_SIGNS)
