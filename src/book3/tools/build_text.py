# 訳文を集めて検査し、Eschalon_JP\text.txt を作る（Eschalon: Book III）
#   訳の出どころ: work/tm.tsv（Book I の訳・用語集）, work/chunks/NN.json + NN.out.tsv（Haiku）, work/fix.tsv（手直し。最優先）
#   出力: test/Eschalon_JP/text.txt, work/check.txt（検査結果）, work/missing.json（未訳）
import os, sys, re, json, glob, csv, collections
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.dirname(__file__))
from chunks import load_tsv, esc, unesc, KEEP
W = os.path.join(ROOT, 'work')
DATA = os.path.join(W, 'pak', 'data')

def lat(b): return b.decode('latin-1')
def lines(fn): return lat(open(os.path.join(DATA, fn), 'rb').read()).split('\r\n')

TM = collections.OrderedDict(load_tsv(os.path.join(W, 'tm.tsv')))
for fn in sorted(glob.glob(os.path.join(W, 'chunks*', '*.json'))):
    src = json.load(open(fn, encoding='utf-8'))
    out = fn[:-5] + '.out.tsv'
    if not os.path.exists(out): continue
    got = {}
    for l in open(out, encoding='utf-8-sig'):
        l = l.rstrip('\n').rstrip('\r')
        if not l.strip(): continue
        p = l.split('\t', 1)
        if len(p) == 2 and p[0].strip().isdigit(): got[int(p[0])] = unesc(p[1])
    for u in src:
        if u['id'] in got and u['en'] not in TM: TM[u['en']] = got[u['id']]
GLOSS = load_tsv(os.path.join(W, 'glossary.tsv'))
TM.update(load_tsv(os.path.join(W, 'fix.tsv')))

units = json.load(open(os.path.join(W, 'units.json'), encoding='utf-8'))
UCAT = {u['en']: u for u in units}

# ---- 検査 ----
issues = []
TOKENS = re.compile(r'<(?:pb|cr|en|pn|dur|min|max|/|[a-z]+)>')
def chk(en, jp, cat):
    def bad(msg): issues.append((cat, msg, en, jp))
    for ch in ('$', '|'):
        if en.count(ch) != jp.count(ch): bad('count %s %d->%d' % (ch, en.count(ch), jp.count(ch)))
    if sorted(TOKENS.findall(en)) != sorted(TOKENS.findall(jp)): bad('tokens %s -> %s' % (TOKENS.findall(en), TOKENS.findall(jp)))
    if en.count('\n') != jp.count('\n'): bad('newlines %d->%d' % (en.count('\n'), jp.count('\n')))
    if cat in ('exe', 'exe-long'):
        if (en[:1] == ' ') != (jp[:1] == ' '): bad('lead space')
        if (en[-1:] == ' ') != (jp[-1:] == ' '): bad('trail space')
        if re.search(r'(^|[ |])[\^&*#]\S', en) and not re.search(r'[\^&*#]', jp): bad('markers lost')
    if cat == 'msg' and re.search(r'[();]', jp): bad('paren/semicolon in msg')
    if cat in ('item', 'npc', 'monster', 'spell') and re.search(r'[",;()]', jp): bad('bad char in name')
    if '\t' in jp: bad('tab')
    w = [x for x in re.findall(r'[A-Za-z]{4,}', TOKENS.sub('', jp)) if x not in ('STEAM', 'Basilisk', 'Games', 'DirectX', 'OpenGL')]
    if w and re.search(r'[぀-ヿ一-鿿]', jp) and cat not in ('item',): bad('latin left: ' + ' '.join(w[:5]))

for en in list(TM):
    u = UCAT.get(en); jp = TM[en]
    if u and u['cat'] in ('exe', 'exe-long') and jp.strip():
        # 連結される断片の前後の空白は英文に合わせる（日本語の隣の空白は描画時に消える）
        lead = en[:len(en) - len(en.lstrip(' '))]; trail = en[len(en.rstrip(' ')):]
        jp = TM[en] = lead + jp.strip(' ') + trail
    chk(en, jp, u['cat'] if u else 'tm')

# ---- 台本の組み直し ----
TEXT_CMDS = {'msg', 'message', 'condition'}   # condition (問い)(Yes)(No): 問いとボタンを訳す（ボタンは はい/いいえ → 確認ダイアログで はい(Y)）
NAME_CMDS = {'cond_item', 'cond_not_item', 'remove_item', 'give_item', 'unlocked_with', 'rename_item', 'drop_item', 'convert_item',
             'init_trade', 'teach_skill', 'npc_disp_change', 'npc_interact', 'cleric_heal', 'cleric_dehex',
             'bonus_att'}   # bonus_att (能力値の名前): exe の訳した名前と比べられる
# 訳さない exe の文字列: クエストのファイルを読む目印（訳すと日誌が空になる）と、効果の名前（台本の gfx (名前) と比べられる）
EXE_KEEP = {'quest_num = ', 'quest_exp = ', 'quest_txt = ', 'quest_nam = ', 'Attack Message', 'Small Smoke', 'Colored Mist',
            'Deflected Projectile', 'Blast Sparks', 'Floor Steam', 'Trap Blast'}
missing = collections.OrderedDict()
USED_NAMES = {}   # 台本の名前引数・csv の名前欄に入れた訳（DLL の Contains が英語に戻せるよう、単独の辞書行を必ず出す）
def tr_script(line, where):
    out = []
    for part in re.split(r'(;)', line):
        m = re.match(r'(\s*)([A-Za-z_]+)(.*)$', part, re.S)
        if part == ';' or not m: out.append(part); continue
        cmd = m.group(2).lower()
        def rep(mm):
            a = mm.group(1)
            if cmd in TEXT_CMDS or cmd in NAME_CMDS:
                t = TM.get(a)
                if t is None:
                    if cmd in TEXT_CMDS: missing[a] = where
                    return mm.group(0)
                if re.search(r'[();]', t): issues.append(('script', 'paren in arg', a, t)); return mm.group(0)
                if cmd in NAME_CMDS: USED_NAMES[a] = t
                return '(' + t + ')'
            return mm.group(0)
        out.append(m.group(1) + m.group(2) + re.sub(r'\(([^()]*)\)', rep, m.group(3)))
    return ''.join(out)

SCRIPT_RE = re.compile(r'(^|;)\s*(cond_touch|cond_item|condition|msg|give_item|remove_item|cond_quest|quest|map_port|user_input)\b.*\(')
def script_shape(line):
    """台本の形（命令名と、訳さない引数）"""
    out = []
    for part in line.split(';'):
        m = re.match(r'\s*([A-Za-z_]+)(.*)$', part, re.S)
        if not m: out.append(part.strip()); continue
        cmd = m.group(1).lower(); rest = m.group(2)
        if cmd in TEXT_CMDS or cmd in NAME_CMDS or cmd == 'user_input': rest = re.sub(r'\([^()]*\)', '()', rest)
        out.append(cmd + ' ' + ' '.join(rest.split()))
    return out
def fix_script(en, jp, where):
    """Haiku が台本の行ごと訳したもの: 品物名などの引数を訳語に揃え、形が崩れていないか調べる"""
    def rep_part(part):
        m = re.match(r'(\s*)([A-Za-z_]+)(.*)$', part, re.S)
        if not m or m.group(2).lower() not in NAME_CMDS: return part
        def rn(mm):
            a = mm.group(1); t = TM.get(a)
            if t is None or a in KEEP or re.search(r'[();]', t): return mm.group(0)
            USED_NAMES[a] = t
            return '(' + t + ')'
        return m.group(1) + m.group(2) + re.sub(r'\(([^()]*)\)', rn, m.group(3))
    out = ';'.join(rep_part(p) for p in jp.split(';'))
    if '<pb>' in en or script_shape(en) == script_shape(out): return out
    # 形が崩れている: 原文の台本に、訳文の表示文（msg/condition/user_input の引数）を順に差し込んで組み直す
    def targs(line):
        r = []
        for part in line.split(';'):
            m = re.match(r'\s*([A-Za-z_]+)(.*)$', part, re.S)
            if m and (m.group(1).lower() in TEXT_CMDS or m.group(1).lower() == 'user_input'): r += re.findall(r'\(([^()]*)\)', m.group(2))
        return r
    ja = targs(out); ea = targs(en)
    if len(ja) != len(ea): issues.append(('script', 'shape', en, out)); return out
    it = iter(ja)
    def rp(part):
        m = re.match(r'(\s*)([A-Za-z_]+)(.*)$', part, re.S)
        if not m or not (m.group(2).lower() in TEXT_CMDS or m.group(2).lower() == 'user_input'): return rep_part(part)
        return m.group(1) + m.group(2) + re.sub(r'\(([^()]*)\)', lambda mm: '(' + next(it) + ')', m.group(3))
    out2 = ';'.join(rp(p) for p in en.split(';'))
    issues.append(('script', 'rebuilt', en, out2))
    return out2

entries = collections.OrderedDict()   # en -> (kind, jp)
POSTFIX = [l.rstrip('\n').split('\t') for l in open(os.path.join(W, 'postfix.tsv'), encoding='utf-8') if l.strip() and not l.startswith('#')]
def put(kind, en, jp):
    if en == jp or not jp: return
    for a, b in POSTFIX: jp = re.sub(a, b, jp)
    k = entries.get(en)
    if k and k[0] != kind: entries[en] = ('B', jp)
    else: entries[en] = (kind, jp)

def fix_quotes(en, jp):
    # 段落の中で 「 が閉じていなければ段落の終わりで閉じる。末尾が 「 のもの（exe の断片）は触らない
    if en.rstrip().endswith('"') and jp.count('「') > jp.count('」') and not jp.rstrip().endswith('「'):
        t = jp.rstrip(); return t + '」' + jp[len(t):]
    return jp
NQ = [0]
for u in units:
    en = u['en']
    if en in KEEP or en in EXE_KEEP: continue
    jp = TM.get(en)
    if jp is None: missing[en] = u['src'][0]; continue
    jp = jp.replace('—', '―')
    if SCRIPT_RE.search(en): jp = fix_script(en, jp, u['src'][0])
    q = fix_quotes(en, jp)
    if q != jp: NQ[0] += 1; jp = q
    if u['cat'] == 'quest':
        # quests.txt は「quest_nam = "..."」「quest_txt = ...」の行で読まれる
        for s in u['src']:
            # 名前の " " は日誌の見出しの目印なので残す（描くときに「」にする）
            if s.endswith(':nam'): put('D', 'quest_nam = "%s"' % en, 'quest_nam = "%s"' % jp)
            if s.endswith(':txt'): put('D', 'quest_txt = %s' % en, 'quest_txt = %s' % jp)
        if u['kinds'] == 'D': continue
    kind = 'B' if u['kinds'] == 'DE' else u['kinds']
    put(kind, en, jp)
print('quotes fixed', NQ[0])
# 呪文・薬の説明の見出し <名前>
for l in lines('magick_descriptions.txt'):
    m = re.fullmatch(r'<(.*)>', l.strip())
    if m and m.group(1) in TM: put('D', l, '<%s>' % TM[m.group(1)])
# 会話の条件行（必要な品物の名前）は名前の訳がそのまま当たる
scripts = json.load(open(os.path.join(W, 'scripts.json'), encoding='utf-8'))
for line, src in scripts.items():
    if src.startswith('csv:'): continue
    t = tr_script(line, src)
    if t != line: put('E' if src.startswith('exe:') else 'D', line, t)
# 敵の配置ファイル（maps/*.ent）の死亡時の台本と、拾い漏れた maps/*.map の台本行:
# drop_item (品物名) は品物表の名前と一致しないとウィジェットになる（eschalon-ja issue #2 と同じ原因）
# ent の記録は「4 バイト + 台本 + CRLF」
for fn in sorted(glob.glob(os.path.join(W, 'pak', 'maps', '*.ent'))) + sorted(glob.glob(os.path.join(W, 'pak', 'maps', '*.map'))):
    ent = fn.endswith('.ent')
    for rec in open(fn, 'rb').read().split(b'\r\n'):
        s = rec[4:] if ent else rec.split(b'\x00')[-1].lstrip(bytes(range(32)))   # 台本の前に 1 バイトの印が付く（鍵の扉 01、レバー 04・05）
        if len(s) < 6 or not re.fullmatch(rb'[a-z_]+\s*[ (\w][\x20-\x7e]*', s): continue
        line = lat(s)
        if line in entries or '(' not in line: continue
        t = tr_script(line, os.path.basename(fn))
        if t != line: put('D', line, t)
# 表示文の中に ; があって tr_script では分けられない行
put('D', 'toggle_switch ; msg (Using this lever does nothing. The adjacent gears sit in a channel within the floor; the channel is filled with gooey, ground-up roaches.)',
    'toggle_switch ; msg (このレバーを動かしても何も起きない。隣の歯車は床の溝に収まっていて、溝には、すり潰されたゴキブリがべっとり詰まっている。)')
# exe の表示用でない判定の文字列のうち、確かめて訳すもの（work/extra.tsv）
for en, jp in load_tsv(os.path.join(W, 'extra.tsv')).items(): put('E', en, jp)

# ---- csv の行 ----
def csv_line(r):
    out = []
    for x in r:
        out.append('"%s"' % x if (',' in x or '"' in x) else x)
    return ','.join(out)
def tr_name(x):
    t = TM.get(x)
    if t is None or x in KEEP: return x
    if re.search(r'[",]', t): issues.append(('csv', 'quote/comma in name', x, t)); return x
    USED_NAMES[x] = t
    return t
def do_csv(fn, cols, script_col=None):
    for raw in lines(fn)[1:]:
        if not raw.strip(): continue
        r = next(csv.reader([raw]))
        if csv_line(r) != raw: print('csv quote style differs:', fn, raw[:80]); continue
        n = list(r)
        for c in cols:
            if c < len(n) and n[c]: n[c] = tr_name(n[c])
        if script_col is not None and n[script_col].strip() not in ('', '*'):
            t = tr_script(n[script_col], 'csv:' + fn)
            if '"' in t: issues.append(('csv', 'quote in script', n[script_col], t))
            else: n[script_col] = t
        if n != r: put('D', raw, csv_line(n))
do_csv('general_items.csv', [2], 19)
do_csv('entities.csv', [0], 38)
do_csv('spells.csv', [0])
do_csv('merchants.csv', [0, 8, 9, 10])
# 名前の単独行（店主名 init_trade (シェルタ) は merchants.csv の行と英語に戻して部分一致で探す。戻せないと見つからず固まる）
for en, jp in USED_NAMES.items():
    if en not in entries: put('D', en, jp); print('name entry added:', en, jp)
# 同じ訳に別の英文が先に当たると、逆引きで別の英文に戻ってしまう
first = {}
for en, (kind, jp) in entries.items(): first.setdefault(jp, en)
for en, jp in USED_NAMES.items():
    if first.get(jp) != en: issues.append(('names', 'reverse maps elsewhere', en, '%s <- %s' % (jp, first.get(jp))))

# ---- 書き出し ----
outdir = os.path.join(ROOT, 'test', 'Eschalon_JP')
os.makedirs(outdir, exist_ok=True)
with open(os.path.join(outdir, 'text.txt'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('# Eschalon: Book III 日本語化 訳文（種別<TAB>英文<TAB>訳文）D=データ E=exe B=両方。\\n=改行\n')
    for en, (kind, jp) in entries.items():
        f.write('%s\t%s\t%s\n' % (kind, esc(en), esc(jp)))
with open(os.path.join(W, 'check.txt'), 'w', encoding='utf-8') as f:
    for cat, msg, en, jp in issues: f.write('%s\t%s\n  EN: %s\n  JP: %s\n' % (cat, msg, esc(en)[:300], esc(jp)[:300]))
json.dump(missing, open(os.path.join(W, 'missing.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
c = collections.Counter(k for k, j in entries.values())
print('entries', len(entries), dict(c), 'issues', len(issues), 'missing', len(missing))
print(collections.Counter(m.split(' ')[0] for _, m, _, _ in issues))
