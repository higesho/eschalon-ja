/*
 * Eschalon: Book I 日本語化パッチ（winmm.dll 代理）
 *
 * ゲームのファイルは書き換えない。起動時にメモリ上のコード（暗号化されていない "code" セクション）だけを直す。
 *   - 文字列リテラル（UTF-16 の BBString）を日本語の文字列に差し替える（参照箇所の即値を書き換え）
 *   - TStream.ReadLine / ReadString: 読んだ英文を辞書で日本語に。辞書になければ UTF-8 として解釈
 *   - TStream.WriteLine / WriteString: 日本語は辞書の英文に戻して書く（セーブは英語版と互換）。辞書外は UTF-8
 *   - DrawText / TextWidth: 日本語を含む文字列は半角空白（改行位置の目印）を消して描く・測る
 *   - incbin のフォント 3 種を日本語フォントに差し替え、gfx.pak の画像は Eschalon_JP\gfx\ に原作との差分（XOR）があれば、かけたものを使う（imgdiff.c）
 * 訳文は Eschalon_JP\text.txt（UTF-8、「種別<TAB>英文<TAB>訳文」）。訳文の改行位置の空白は読み込み時に自動で入れる。
 */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <intrin.h>

void proxy_init(void);

typedef struct BBString { void *clas; int refs; int length; uint16_t buf[1]; } BBString;

/* アドレスは固定値を持たず、起動時に exe の code セクションをパターン検索して求める（sigs.h、resolve()） */
static uint32_t g_strcls, g_bbempty, g_bbnull;
static uint32_t g_fromshorts, g_readstream, g_drawtext, g_textwidth, g_loadfont, g_pakcreate;
static uint32_t g_readline, g_writeline, g_readstr, g_writestr;
static uint32_t g_code_lo, g_code_hi, g_data_lo, g_data_hi;
#define STRCLS      ((void *)g_strcls)
#define BBEMPTY     ((BBString *)g_bbempty)
#define BBNULL      ((void *)g_bbnull)
#define FN_FROMSHORTS g_fromshorts   /* bbStringFromShorts(const ushort*, int) */
#define FN_READSTREAM g_readstream   /* ReadStream(url:Object) */

#define A_DRAWTEXT   g_drawtext
#define A_TEXTWIDTH  g_textwidth
#define A_LOADFONT   g_loadfont
#define A_PAKCREATE  g_pakcreate
#define A_READLINE   g_readline
#define A_WRITELINE  g_writeline
#define A_READSTR    g_readstr
#define A_WRITESTR   g_writestr

#define CODE_LO g_code_lo
#define CODE_HI g_code_hi
#define DATA_LO g_data_lo
#define DATA_HI g_data_hi

typedef BBString *(__cdecl *FromShorts_t)(const uint16_t *, int);
typedef void *(__cdecl *ReadStream_t)(void *);
typedef int (__cdecl *SRW_t)(void *self, void *buf, int n);

static char g_dir[MAX_PATH];      /* ...\Eschalon_JP\ */
static FILE *g_log;

static void logf(const char *fmt, ...)
{
    va_list ap;
    if (!g_log) return;
    va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
}

/* ---------- 文字列 ---------- */
static BBString *static_str(const uint16_t *s, int n)
{
    BBString *b = (BBString *)HeapAlloc(GetProcessHeap(), 0, 12 + 2 * (n + 1));
    b->clas = STRCLS; b->refs = 0x7fffffff; b->length = n;
    memcpy(b->buf, s, 2 * n); b->buf[n] = 0;
    return b;
}
static BBString *gc_str(const uint16_t *s, int n)
{
    if (n <= 0) return BBEMPTY;
    return ((FromShorts_t)FN_FROMSHORTS)(s, n);
}

static int is_wide(uint16_t c)
{
    return c >= 0x2e80 || c == 0x2026 || c == 0x2025 || c == 0x2014 || c == 0x2015 || c == 0x25cb || c == 0x25cf;
}
/* 行頭に置かない文字 */
static int no_start(uint16_t c)
{
    static const uint16_t t[] = { 0x3001, 0x3002, 0xff0c, 0xff0e, 0x30fb, 0xff1a, 0xff1b, 0xff1f, 0xff01, 0x30fc,
        0x300d, 0x300f, 0xff09, 0xff3d, 0xff5d, 0x3009, 0x300b, 0x3011, 0x2026, 0x2025, 0x301c, 0xff5e,
        0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083, 0x3085, 0x3087, 0x308e,
        0x30a1, 0x30a3, 0x30a5, 0x30a7, 0x30a9, 0x30c3, 0x30e3, 0x30e5, 0x30e7, 0x30ee, 0x30f5, 0x30f6,
        0x309d, 0x309e, 0x30fd, 0x30fe, 0x3005, '.', ',', '!', '?', ')', ']', '}', ':', ';', '%', 0 };
    const uint16_t *p;
    for (p = t; *p; p++) if (*p == c) return 1;
    return 0;
}
/* 行末に置かない文字 */
static int no_end(uint16_t c)
{
    return c == 0x300c || c == 0x300e || c == 0xff08 || c == 0xff3b || c == 0xff5b || c == 0x3008 || c == 0x300a ||
           c == 0x3010 || c == '(' || c == '[' || c == '{' || c == '+' || c == '-';
}
static int is_marker(uint16_t c) { return c == '^' || c == '&' || c == '*' || c == '#'; }
/* 英数字（日本語との間で改行してよい半角文字） */
static int is_word(uint16_t c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '$' || (c >= 0xc0 && c <= 0xff); }

/* 日本語の文字の間に改行目印の半角空白を入れる。色付きの語（^&*# で始まる語）は各文字に印を付け直す */
/* color: exe の文字列（^&*# が色指定）。データ側では * は段落区切りなので印を付け直さない。
   ただし台本の質問の文には「&はい」のような色の語があるので、日本語の字の前の & だけは色の印として扱う */
static int add_breaks(const uint16_t *in, int n, uint16_t *out, int color)
{
    int i, o = 0;
    uint16_t mark = 0;
    for (i = 0; i < n; i++) {
        uint16_t c = in[i];
        /* 本と語りの画面は * を段落区切りとして読み、その直前の語（空白の後から * まで）を捨てる。
           英文は「… *次の段落」の形なので、日本語でも * の前に区切りの空白を置く（描くときは strip で消える） */
        if (!color && c == '*' && o > 0 && out[o - 1] != ' ' && out[o - 1] != '\n' && out[o - 1] != '|' &&
            out[o - 1] != '"' && out[o - 1] != '(' && out[o - 1] != '*') out[o++] = ' ';
        if (c == ' ' || c == '|' || c == '\n') mark = 0;
        else if (i + 1 < n && ((color && is_marker(c) && in[i + 1] != ' ' && in[i + 1] != '|' && !is_marker(in[i + 1])) ||
                               (!color && c == '&' && is_wide(in[i + 1])))) {
            /* 色の印は語の頭でだけ効くので、日本語の途中にあれば前で区切る */
            if (i > 0 && in[i - 1] != ' ' && in[i - 1] != '|' && in[i - 1] != '\n' && !is_marker(in[i - 1])) out[o++] = ' ';
            mark = c;
            out[o++] = c;
            continue;
        }
        if (i > 0) {
            uint16_t a = in[i - 1];
            if (!is_marker(a) && ((is_wide(a) && (is_wide(c) || is_word(c))) || (is_word(a) && is_wide(c))) &&
                !no_start(c) && !no_end(a)) {
                out[o++] = ' ';
                if (mark && !is_marker(c)) out[o++] = mark;
            }
        }
        out[o++] = c;
    }
    return o;
}

static int has_wide(const BBString *s)
{
    int i;
    for (i = 0; i < s->length; i++) if (is_wide(s->buf[i])) return 1;
    return 0;
}

/* ---------- 辞書（バイト列 → 日本語 BBString） ---------- */
typedef struct Ent { struct Ent *next; uint32_t h; int n; uint8_t *key; BBString *jp; } Ent;
typedef struct { Ent **b; int nb; } Map;
static Map g_data, g_exe;
typedef struct Rev { struct Rev *next; uint32_t h; BBString *jp; uint8_t *en; int n; } Rev;
static Rev **g_rev; static int g_nrev = 65536;

static uint32_t hashb(const uint8_t *p, int n)
{
    uint32_t h = 2166136261u; int i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
static uint32_t hashw(const uint16_t *p, int n)
{
    uint32_t h = 2166136261u; int i;
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; }
    return h;
}
static void map_init(Map *m) { m->nb = 65536; m->b = (Ent **)calloc(m->nb, sizeof(Ent *)); }
static Ent *map_get(Map *m, const uint8_t *p, int n)
{
    uint32_t h = hashb(p, n); Ent *e;
    if (!m->b) return 0;
    for (e = m->b[h & (m->nb - 1)]; e; e = e->next)
        if (e->h == h && e->n == n && !memcmp(e->key, p, n)) return e;
    return 0;
}
static void map_put(Map *m, const uint8_t *p, int n, BBString *jp)
{
    uint32_t h = hashb(p, n); Ent *e;
    if (map_get(m, p, n)) return;
    e = (Ent *)malloc(sizeof(Ent));
    e->h = h; e->n = n; e->key = (uint8_t *)malloc(n + 1); memcpy(e->key, p, n); e->jp = jp;
    e->next = m->b[h & (m->nb - 1)]; m->b[h & (m->nb - 1)] = e;
}
static Rev *rev_get(const BBString *s)
{
    uint32_t h = hashw(s->buf, s->length); Rev *r;
    for (r = g_rev[h & (g_nrev - 1)]; r; r = r->next)
        if (r->h == h && r->jp->length == s->length && !memcmp(r->jp->buf, s->buf, 2 * s->length)) return r;
    return 0;
}
static void rev_put(BBString *jp, const uint8_t *en, int n)
{
    Rev *r;
    if (rev_get(jp)) return;
    r = (Rev *)malloc(sizeof(Rev));
    r->h = hashw(jp->buf, jp->length); r->jp = jp; r->en = (uint8_t *)malloc(n + 1); memcpy(r->en, en, n); r->n = n;
    r->next = g_rev[r->h & (g_nrev - 1)]; g_rev[r->h & (g_nrev - 1)] = r;
}

/* UTF-8 → UTF-16。不正なら -1 */
static int utf8_dec(const uint8_t *p, int n, uint16_t *out)
{
    int i = 0, o = 0;
    while (i < n) {
        uint8_t c = p[i];
        if (c < 0x80) { out[o++] = c; i++; }
        else if ((c & 0xe0) == 0xc0 && i + 1 < n && (p[i + 1] & 0xc0) == 0x80) {
            out[o++] = (uint16_t)(((c & 0x1f) << 6) | (p[i + 1] & 0x3f)); i += 2;
        } else if ((c & 0xf0) == 0xe0 && i + 2 < n && (p[i + 1] & 0xc0) == 0x80 && (p[i + 2] & 0xc0) == 0x80) {
            out[o++] = (uint16_t)(((c & 0x0f) << 12) | ((p[i + 1] & 0x3f) << 6) | (p[i + 2] & 0x3f)); i += 3;
        } else return -1;
    }
    return o;
}
static int unescape(char *s)
{
    char *r = s, *w = s;
    while (*r) {
        if (*r == '\\' && r[1]) {
            r++;
            if (*r == 'n') *w++ = '\n'; else if (*r == 'r') *w++ = '\r'; else if (*r == 't') *w++ = '\t'; else *w++ = *r;
            r++;
        } else *w++ = *r++;
    }
    *w = 0;
    return (int)(w - s);
}

/* text.txt を読む */
static int load_text(void)
{
    char path[MAX_PATH]; FILE *f; static char line[65536]; int cnt = 0;
    static uint16_t w[32768], w2[65536];
    sprintf(path, "%stext.txt", g_dir);
    f = fopen(path, "rb");
    if (!f) { logf("text.txt not found"); return 0; }
    while (fgets(line, sizeof line, f)) {
        char *t1, *t2, *en, *jp; int ln, en_n, jp_n, wn, bn;
        ln = (int)strlen(line);
        while (ln && (line[ln - 1] == '\n' || line[ln - 1] == '\r')) line[--ln] = 0;
        if (!ln || line[0] == '#') continue;
        if (line[0] == (char)0xef && line[1] == (char)0xbb && line[2] == (char)0xbf) memmove(line, line + 3, ln - 2);
        t1 = strchr(line, '\t'); if (!t1) continue;
        t2 = strchr(t1 + 1, '\t'); if (!t2) continue;
        *t1 = 0; *t2 = 0; en = t1 + 1; jp = t2 + 1;
        if (!*jp) continue;
        if (line[0] != 'D' && line[0] != 'E' && line[0] != 'B') continue;
        en_n = unescape(en); jp_n = unescape(jp);
        {   /* 英文は UTF-8 で書いてある → Latin-1 のバイト列に */
            int k, o = 0;
            wn = utf8_dec((uint8_t *)en, en_n, w);
            if (wn < 0) continue;
            for (k = 0; k < wn; k++) en[o++] = (char)(w[k] & 0xff);
            en_n = o;
        }
        wn = utf8_dec((uint8_t *)jp, jp_n, w);
        if (wn < 0) { logf("bad utf8: %s", en); continue; }
        bn = add_breaks(w, wn, w2, line[0] == 'E');
        {
            BBString *s = static_str(w2, bn);
            if (line[0] != 'E') map_put(&g_data, (uint8_t *)en, en_n, s);
            if (line[0] != 'D') map_put(&g_exe, (uint8_t *)en, en_n, s);
            rev_put(s, (uint8_t *)en, en_n);
            cnt++;
        }
    }
    fclose(f);
    logf("text: %d entries", cnt);
    return cnt;
}

/* ---------- コード書き換え ---------- */
static void wr(uint32_t a, const void *p, int n)
{
    DWORD old;
    VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
}
static void wr32(uint32_t a, uint32_t v) { wr(a, &v, 4); }
static void jmp_to(uint32_t from, void *to)
{
    uint8_t b[5]; int32_t rel = (int32_t)((uint32_t)to - (from + 5));
    b[0] = 0xe9; memcpy(b + 1, &rel, 4); wr(from, b, 5);
}
/* 先頭 n バイト（命令の切れ目）を写したトランポリンを作り、関数の頭を hook へ飛ばす */
static void *hook(uint32_t a, int n, const char *expect, void *fn)
{
    uint8_t *t;
    if (memcmp((void *)a, expect, n)) { logf("hook %08x: bytes differ", a); return 0; }
    t = (uint8_t *)VirtualAlloc(0, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, (void *)a, n);
    t[n] = 0xe9; *(int32_t *)(t + n + 1) = (int32_t)((a + n) - ((uint32_t)t + n + 5));
    jmp_to(a, fn);
    return t;
}

/* ---------- 描画 ---------- */
typedef void (__cdecl *DrawText_t)(BBString *, float, float);
typedef int (__cdecl *TextWidth_t)(BBString *);
typedef void *(__cdecl *LoadFont_t)(void *, int, int);
typedef void *(__cdecl *PakCreate_t)(void *, void *, BBString *, BBString *, int, int);
static DrawText_t o_DrawText;
static TextWidth_t o_TextWidth;
static LoadFont_t o_LoadFont;
static PakCreate_t o_PakCreate;

/* セーブ一覧の日付 "08 Dec 2026  22:33:30" を "2026/12/08  22:33:30" で描く（セーブの中身は英語版のまま） */
static BBString *fix_date(BBString *s)
{
    static const char *mon = "JanFebMarAprMayJunJulAugSepOctNovDec";
    uint16_t t[32]; int m, i, n = s->length;
    const uint16_t *b = s->buf;
    if (n < 11 || n > 30 || b[2] != ' ' || b[6] != ' ' || b[0] < '0' || b[0] > '9' || b[1] < '0' || b[1] > '9') return s;
    for (i = 7; i < 11; i++) if (b[i] < '0' || b[i] > '9') return s;
    for (m = 0; m < 12; m++) if (b[3] == mon[m * 3] && b[4] == mon[m * 3 + 1] && b[5] == mon[m * 3 + 2]) break;
    if (m == 12) return s;
    t[0] = b[7]; t[1] = b[8]; t[2] = b[9]; t[3] = b[10]; t[4] = '/';
    t[5] = '0' + (m + 1) / 10; t[6] = '0' + (m + 1) % 10; t[7] = '/'; t[8] = b[0]; t[9] = b[1];
    for (i = 11; i < n; i++) t[i - 1] = b[i];
    return gc_str(t, n - 1);
}

static BBString *strip(BBString *s)
{
    uint16_t tmp[4096]; int i, o = 0;
    if (s && (void *)s != BBNULL && s->clas == STRCLS && s->length >= 11 && s->length <= 30 && s->buf[2] == ' ') s = fix_date(s);
    if (!s || s == BBNULL || s->length == 0 || s->length > 4096 || !has_wide(s)) return s;
    for (i = 0; i < s->length; i++) {
        uint16_t c = s->buf[i];
        /* 日本語に隣り合う半角空白だけを消す（英単語の間の空白は残す） */
        if (c == ' ' && ((i > 0 && is_wide(s->buf[i - 1])) || (i + 1 < s->length && is_wide(s->buf[i + 1])))) continue;
        tmp[o++] = c;
    }
    if (o == s->length) return s;
    return gc_str(tmp, o);
}
/* 質問やお知らせの窓は「行のここまでの幅」を TextWidth で測り、その右に次の語を描く。行が「2 」のように半角＋空白で終わり、次の語が日本語で始まると、
   測るときは空白が残るのに、語をつないだ行全体では strip() が空白を消すので、その次の語が重なる（「材料を2つ使わ」）。
   測った直後（呼び出しの間隔が 0x1a か 0x1d バイト）に描く語なら、その空白の分だけ左に寄せる */
static uint32_t g_pre_ra, g_pre_h; static int g_pre_n; static BBString *g_space;
static int measure(BBString *s, uint32_t ra)
{
    int n;
    g_pre_ra = 0;
    if (s && (void *)s != BBNULL && s->clas == STRCLS && (n = s->length) >= 1 && s->buf[n - 1] == ' ' && !(n > 1 && is_wide(s->buf[n - 2]))) {
        g_pre_ra = ra; g_pre_n = n; g_pre_h = hashw(s->buf, n);
    }
    return o_TextWidth(strip(s));
}
static float word_shift(BBString *s, uint32_t ra)
{
    uint32_t p = g_pre_ra;
    g_pre_ra = 0;
    if (!p || (ra - p != 0x1a && ra - p != 0x1d) || !s || (void *)s == BBNULL || s->clas != STRCLS || s->length < 1 || !is_wide(s->buf[0])) return 0;
    if (s->length == g_pre_n && hashw(s->buf, s->length) == g_pre_h) return 0;   /* 測った文そのものを描く（中央ぞろえなど） */
    /* TextWidth は 1 字ごとの幅を足すだけなので、末尾の空白の分は空白 1 個の幅と同じ。静的な文字列を今のフォントで測る（ゲームの文字列は作らない） */
    if (!g_space) { static const uint16_t c = ' '; g_space = static_str(&c, 1); }
    return (float)o_TextWidth(g_space);
}
#ifdef ESCJP_TEST
/* テスト用: 描いた文字列を drawn.txt に記録する（J=日本語を含む: x y 幅 英文の幅 / A=英字だけ）。はみ出し・未訳の確認用 */
static FILE *g_drawn;
static uint32_t g_seen[1 << 20];
static int seen_add(uint32_t h)
{
    uint32_t i = h & ((1 << 20) - 1);
    if (!h) h = 1;
    while (g_seen[i]) { if (g_seen[i] == h) return 0; i = (i + 1) & ((1 << 20) - 1); }
    g_seen[i] = h; return 1;
}
static void put_u8(FILE *f, const BBString *s)
{
    int i;
    for (i = 0; i < s->length; i++) {
        unsigned c = s->buf[i];
        if (c == '\n') { fputs("\\n", f); continue; }
        if (c < 0x80) fputc(c, f);
        else if (c < 0x800) { fputc(0xc0 | (c >> 6), f); fputc(0x80 | (c & 63), f); }
        else { fputc(0xe0 | (c >> 12), f); fputc(0x80 | ((c >> 6) & 63), f); fputc(0x80 | (c & 63), f); }
    }
}
static BBString *latin_str(const uint8_t *p, int n);
static void log_draw(BBString *s, float x, float y)
{
    int wide, i, alpha = 0, w, wen = -1; uint32_t h; Rev *r;
    if (!g_drawn || !s || (void *)s == BBNULL || s->clas != STRCLS || s->length == 0 || s->length > 4000) return;
    wide = has_wide(s);
    if (!wide) {
        for (i = 0; i + 2 < s->length; i++) {
            uint16_t a = s->buf[i] | 32, b = s->buf[i + 1] | 32, c = s->buf[i + 2] | 32;
            if (a >= 'a' && a <= 'z' && b >= 'a' && b <= 'z' && c >= 'a' && c <= 'z') { alpha = 1; break; }
        }
        if (!alpha) return;
        if (!seen_add(hashw(s->buf, s->length))) return;
        fprintf(g_drawn, "A\t%d\t%d\t-\t-\t", (int)x, (int)y); put_u8(g_drawn, s); fputc('\n', g_drawn); fflush(g_drawn);
        return;
    }
    h = hashw(s->buf, s->length) ^ ((uint32_t)(int)x * 2654435761u) ^ ((uint32_t)(int)y * 40503u);
    if (!seen_add(h)) return;
    w = o_TextWidth(strip(s));
    r = rev_get(s);
    if (r) wen = o_TextWidth(latin_str(r->en, r->n));
    fprintf(g_drawn, "J\t%d\t%d\t%d\t%d\t", (int)x, (int)y, w, wen); put_u8(g_drawn, s); fputc('\n', g_drawn); fflush(g_drawn);
}
static void __cdecl hk_DrawText(BBString *s, float x, float y) { x -= word_shift(s, (uint32_t)_ReturnAddress()); log_draw(s, x, y); o_DrawText(strip(s), x, y); }
#else
static void __cdecl hk_DrawText(BBString *s, float x, float y) { x -= word_shift(s, (uint32_t)_ReturnAddress()); o_DrawText(strip(s), x, y); }
#endif
static int __cdecl hk_TextWidth(BBString *s) { return measure(s, (uint32_t)_ReturnAddress()); }
int imgdiff_build(const char *gamedir, const char *diff, const char *name, const char *out);
static int url_has(void *url, const char *k)
{
    BBString *s = (BBString *)url; int i, j, n = (int)strlen(k);
    if (!s || s->clas != STRCLS) return 0;
    for (i = 0; i + n <= s->length; i++) {
        for (j = 0; j < n && s->buf[i + j] == (uint16_t)k[j]; j++) ;
        if (j == n) return 1;
    }
    return 0;
}
static void *__cdecl hk_LoadFont(void *url, int size, int style)
{
    void *r;
    /* 見出しフォント（原作 celtic/kelt は字面が小さい）は日本語では 8 割の大きさにする */
    if ((url_has(url, "celtic") || url_has(url, "kelt")) && size >= 16) size = (size * 9 + 5) / 10;
    r = o_LoadFont(url, size, style);
    logf("LoadImageFont size %d style %d -> %p", size, style, r);
    return r;
}

/* gfx.pak の画像を Eschalon_JP\gfx\ のファイルで置き換える */
static void *__cdecl hk_PakCreate(void *self, void *url, BBString *proto, BBString *path, int rd, int wrt)
{
    if (path && path != (BBString *)BBNULL && path->length > 0 && path->length < 200) {
        char fn[MAX_PATH * 2]; int i, o = (int)strlen(g_dir);
        strcpy(fn, g_dir); strcpy(fn + o, "gfx\\"); o += 4;
        for (i = 0; i < path->length; i++) fn[o++] = (char)path->buf[i];
        fn[o] = 0;
        if (GetFileAttributesA(fn) != INVALID_FILE_ATTRIBUTES) {
            uint16_t w[MAX_PATH * 2]; int n = 0; void *st;
            char game[MAX_PATH], out[MAX_PATH * 2], nm[MAX_PATH]; char *q;
            /* gfx\ の PNG は原作との差分。原作の画像にかけて cache\ に書き出し、それを読ませる */
            strcpy(game, g_dir); game[strlen(game) - 1] = 0;
            q = strrchr(game, '\\'); if (q) q[1] = 0;
            strcpy(nm, fn + strlen(g_dir) + 4);
            sprintf(out, "%scache", g_dir); CreateDirectoryA(out, 0);
            sprintf(out, "%scache\\%s", g_dir, nm);
            if (!imgdiff_build(game, fn, nm, out)) {
                GetTempPathA(MAX_PATH, out); strcat(out, "Eschalon_JP"); CreateDirectoryA(out, 0);
                strcat(out, "\\"); strcat(out, nm);
                if (!imgdiff_build(game, fn, nm, out)) { logf("imgdiff failed %s", nm); return o_PakCreate(self, url, proto, path, rd, wrt); }
            }
            strcpy(fn, out);
            for (i = 0; fn[i]; i++) w[n++] = (uint8_t)fn[i];
            st = ((ReadStream_t)FN_READSTREAM)(gc_str(w, n));
            logf("pak override %s -> %p", fn, st);
            if (st && st != BBNULL) return st;
        }
    }
    return o_PakCreate(self, url, proto, path, rd, wrt);
}

/* ---------- ストリーム ---------- */
static BBString *from_bytes(const uint8_t *p, int n)
{
    static uint16_t w[65536];
    Ent *e; int i, wn;
    if (n <= 0) return BBEMPTY;
    e = map_get(&g_data, p, n);
    if (!e) e = map_get(&g_exe, p, n);   /* exe だけの訳（呪文名など）もセーブから読み戻す */
    if (e) return e->jp;
    if (n < 65536) {
        int multi = 0;
        for (i = 0; i < n; i++) if (p[i] >= 0xe0) { multi = 1; break; }
        if (multi && (wn = utf8_dec(p, n, w)) > 0) return gc_str(w, wn);
    }
    {
        uint16_t *t = n < 65536 ? w : (uint16_t *)malloc(2 * n); BBString *r;
        for (i = 0; i < n; i++) t[i] = p[i];
        r = gc_str(t, n);
        if (t != w) free(t);
        return r;
    }
}

static BBString *__cdecl hk_ReadLine(void *self)
{
    static uint8_t *buf; static int cap;
    int n = 0;
    SRW_t rd = *(SRW_t *)(*(char **)self + 0x48);
    if (!buf) { cap = 4096; buf = (uint8_t *)malloc(cap); }
    for (;;) {
        uint8_t ch = 0;
        if (rd(self, &ch, 1) != 1 || ch == 0 || ch == 10) break;
        if (ch == 13) continue;
        if (n == cap) { cap *= 2; buf = (uint8_t *)realloc(buf, cap); }
        buf[n++] = ch;
    }
#ifdef ESCJP_TEST
    if (n > 10 && !memcmp(buf, "drop_item", 9)) logf("ReadLine %.*s -> %s", n, buf, map_get(&g_data, buf, n) ? "jp" : "en");
#endif
    return from_bytes(buf, n);
}
static BBString *__cdecl hk_ReadString(void *self, int n)
{
    SRW_t rb = *(SRW_t *)(*(char **)self + 0x50);
    uint8_t sb[4096], *p = n <= (int)sizeof sb ? sb : (uint8_t *)malloc(n);
    BBString *r;
    if (n <= 0) return BBEMPTY;
    rb(self, p, n);
    r = from_bytes(p, n);
    if (p != sb) free(p);
    return r;
}
/* 書く前に: 辞書の訳文なら英文に戻す。Latin-1 に収まればそのまま、収まらなければ UTF-8 */
static uint8_t *to_bytes(BBString *s, int *outn, uint8_t *sb, int sbn)
{
    Rev *r; int i, n = 0, wide = 0; uint8_t *p;
    if (s->length == 0) { *outn = 0; return sb; }
    r = rev_get(s);
    if (r) { *outn = r->n; return r->en; }
    for (i = 0; i < s->length; i++) if (s->buf[i] > 0xff) { wide = 1; break; }
    p = 3 * s->length <= sbn ? sb : (uint8_t *)malloc(3 * s->length);
    for (i = 0; i < s->length; i++) {
        uint16_t c = s->buf[i];
        if (!wide || c < 0x80) p[n++] = (uint8_t)c;
        else if (c < 0x800) { p[n++] = 0xc0 | (c >> 6); p[n++] = 0x80 | (c & 0x3f); }
        else { p[n++] = 0xe0 | (c >> 12); p[n++] = 0x80 | ((c >> 6) & 0x3f); p[n++] = 0x80 | (c & 0x3f); }
    }
    *outn = n;
    return p;
}
static int __cdecl hk_WriteLine(void *self, BBString *s)
{
    uint8_t sb[8192], *p; int n, ok;
    SRW_t wrf = *(SRW_t *)(*(char **)self + 0x4c);
    p = to_bytes(s, &n, sb, sizeof sb);
    ok = wrf(self, p, n) == n;
    if (p != sb && !rev_get(s)) free(p);
    if (ok) ok = wrf(self, "\r\n", 2) == 2;
    return ok;
}
static int __cdecl hk_WriteString(void *self, BBString *s)
{
    uint8_t sb[8192], *p; int n;
    SRW_t wb = *(SRW_t *)(*(char **)self + 0x54);
    p = to_bytes(s, &n, sb, sizeof sb);
    if (n) wb(self, p, n);
    if (p != sb && !rev_get(s)) free(p);
    return 0;
}

/* ---------- 英語名に依存する処理 ---------- */
static uint32_t g_mid, g_instr, g_slice, g_line, g_dialog;
#define FN_MID   g_mid     /* Mid(str, start, len) */
#define FN_INSTR g_instr   /* Instr(hay, needle, start) */
typedef BBString *(__cdecl *Mid_t)(BBString *, int, int);
typedef int (__cdecl *Instr_t)(BBString *, BBString *, int);
static BBString *latin_str(const uint8_t *p, int n)
{
    uint16_t w[1024]; int i;
    if (n > 1024) n = 1024;
    for (i = 0; i < n; i++) w[i] = p[i];
    return gc_str(w, n);
}
/* 巻物名から呪文名を取る Mid(名前, 11): 英文で切り出して訳す（len は日本語の長さなので使わない） */
static BBString *__cdecl hk_Mid(BBString *s, int start, int len)
{
    Rev *r = (s && s != (BBString *)BBNULL && s->length) ? rev_get(s) : 0;
    if (r) {
        int st = start - 1, n; Ent *e;
        if (st < 0) st = 0;
        if (st > r->n) st = r->n;
        n = r->n - st;
        e = map_get(&g_exe, r->en + st, n);
        if (!e) e = map_get(&g_data, r->en + st, n);
        logf("Mid %d -> %.*s %s", start, n, r->en + st, e ? "(jp)" : "");
        return e ? e->jp : latin_str(r->en + st, n);
    }
    return ((Mid_t)FN_MID)(s, start, len);
}
/* アイテム名の部分一致（"Mace" など）: 名前を英文に戻して調べる。
   探す側の語も、訳されているもの（"Wizard's Hat"、"Harpoon" など）は英文に戻す */
static int __cdecl hk_Instr(BBString *hay, BBString *needle, int start)
{
    Rev *r = (hay && hay != (BBString *)BBNULL && hay->length) ? rev_get(hay) : 0;
    if (r) hay = latin_str(r->en, r->n);
    r = (needle && needle != (BBString *)BBNULL && needle->length) ? rev_get(needle) : 0;
    if (r) needle = latin_str(r->en, r->n);
    return ((Instr_t)FN_INSTR)(hay, needle, start);
}
/* 効果音 PlaySfx(名前): "sound/" + 名前 + ".wav" を読む。"Cursed" は状態の名前（表示する）と効果音の名前を兼ねていて、
   訳したままだと音が見つからず、空の音を鳴らそうとして落ちる。英文に戻して渡す */
typedef int (__cdecl *PlaySfx_t)(BBString *);
static PlaySfx_t o_PlaySfx;
static int __cdecl hk_PlaySfx(BBString *s)
{
    Rev *r = (s && s != (BBString *)BBNULL && s->length && has_wide(s)) ? rev_get(s) : 0;
    if (r) { logf("PlaySfx %.*s", r->n, r->en); s = latin_str(r->en, r->n); }
    return o_PlaySfx(s);
}
static void patch_call(uint32_t site, uint32_t expect, void *fn)
{
    int32_t rel = *(int32_t *)(site + 1);
    if (*(uint8_t *)site != 0xe8 || site + 5 + rel != expect) { logf("call site %08x differs", site); return; }
    wr32(site + 1, (uint32_t)fn - (site + 5));
}
/* ---------- 確認ダイアログ Dialog(msg, b1, b2) ----------
   ボタンの頭文字がホットキー（Yes→Y）。日本語ラベルには英語の頭文字を「はい(Y)」と添え、
   ホットキーはその括弧の字から取る。頭文字の下線は日本語では意味がないので描かない */
#define FN_DIALOG g_dialog
#define FN_SLICE  g_slice    /* str[a..b] */
#define FN_LINE   g_line     /* DrawLine(x, y, x2, y2, last) */
typedef int (__cdecl *Dialog_t)(BBString *, BBString *, BBString *);
typedef BBString *(__cdecl *Slice_t)(BBString *, int, int);
typedef void (__cdecl *Line_t)(float, float, float, float, int);
static Dialog_t o_Dialog;
static struct { BBString *jp, *hint; } g_hint[64]; static int g_nhint;
static BBString *add_hint(BBString *b)
{
    Rev *r; uint16_t w[256]; int i, n;
    if (!b || b == (BBString *)BBNULL || b->length == 0 || b->length > 250 || !has_wide(b)) return b;
    for (i = 0; i < g_nhint; i++) if (g_hint[i].jp == b) return g_hint[i].hint;
    r = rev_get(b);
    if (!r || !r->n || !isalpha(r->en[0])) return b;
    n = b->length; memcpy(w, b->buf, 2 * n);
    w[n++] = '('; w[n++] = (uint16_t)toupper(r->en[0]); w[n++] = ')';
    if (g_nhint < 64) { g_hint[g_nhint].jp = b; g_hint[g_nhint].hint = static_str(w, n); return g_hint[g_nhint++].hint; }
    return b;
}
static int __cdecl hk_Dialog(BBString *msg, BBString *b1, BBString *b2)
{
    return o_Dialog(msg, add_hint(b1), add_hint(b2));
}
static BBString *__cdecl hk_SliceHot(BBString *s, int a, int b)
{
    int n = s ? s->length : 0;
    if (n >= 4 && s->buf[n - 1] == ')' && s->buf[n - 3] == '(' && has_wide(s)) return gc_str(&s->buf[n - 2], 1);
    return ((Slice_t)FN_SLICE)(s, a, b);
}
static BBString *__cdecl hk_SliceDraw(BBString *s, int a, int b)
{
    if (s && s->length && has_wide(s)) return BBEMPTY;
    return ((Slice_t)FN_SLICE)(s, a, b);
}
static void __cdecl hk_Line(float x, float y, float x2, float y2, int last)
{
    if (x == x2) return;
    ((Line_t)FN_LINE)(x, y, x2, y2, last);
}
/* ---------- パターン検索 ---------- */
#include "sigs.h"
static uint32_t g_sig[S_COUNT];

/* "55 89 e5 ?? ..." を code セクションから探す。一致がちょうど 1 か所なら 位置+off、なければ 0 */
static uint32_t sig_find(const Sig *g)
{
    uint8_t b[256], m[256]; int n = 0; const char *p = g->pat; uint32_t a, hit = 0; int hits = 0, k = -1, i;
    while (*p && n < 256) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    for (i = 0; i < n; i++) if (m[i]) { k = i; break; }
    if (k < 0) return 0;
    for (a = CODE_LO; a + n <= CODE_HI; a++) {
        const uint8_t *c = (const uint8_t *)a;
        if (c[k] != b[k]) continue;
        for (i = 0; i < n; i++) if (m[i] && c[i] != b[i]) break;
        if (i < n) continue;
        if (++hits > 1) break;
        hit = a;
    }
    if (hits != 1) { logf("sig %s: %d hits", g->name, hits); return 0; }
    return hit + g->off;
}
static uint32_t call_target(uint32_t site)
{
    if (!site || site < CODE_LO || site + 5 > CODE_HI || *(uint8_t *)site != 0xe8) return 0;
    return site + 5 + *(int32_t *)(site + 1);
}
/* a を含む関数の範囲（前後の "55 89 e5" = push ebp; mov ebp, esp で区切る） */
static void func_range(uint32_t a, uint32_t *lo, uint32_t *hi)
{
    uint32_t p;
    for (p = a; p > CODE_LO && memcmp((void *)p, "\x55\x89\xe5", 3); p--) ;
    *lo = p;
    for (p = a + 1; p + 3 <= CODE_HI && memcmp((void *)p, "\x55\x89\xe5", 3); p++) ;
    *hi = p;
}

static void patch_dialog(void)
{
    uint32_t lo, hi, a; int nhot = 0, nsl = 0, nln = 0;
    if (!g_dialog || !g_slice || !g_line) { logf("dialog: not found"); return; }
    o_Dialog = (Dialog_t)hook(FN_DIALOG, 6, "\x55\x89\xe5\x83\xec\x4c", hk_Dialog);
    if (!o_Dialog) return;
    /* ダイアログ関数の中の str[a..b]: 先の 2 つはホットキーの取り出し、残りは頭文字の切り出し（下線用）。DrawLine は下線 */
    func_range(g_dialog + 1, &lo, &hi);
    for (a = g_dialog + 5; a + 5 <= hi; a++) {
        uint32_t t = call_target(a);
        if (t == g_slice) { if (nhot < 2) { patch_call(a, FN_SLICE, hk_SliceHot); nhot++; } else { patch_call(a, FN_SLICE, hk_SliceDraw); nsl++; } a += 4; }
        else if (t == g_line) { patch_call(a, FN_LINE, hk_Line); nln++; a += 4; }
    }
    logf("dialog: hot %d, slice %d, line %d", nhot, nsl, nln);   /* Steam 1.05: 2, 11, 11 */
}

/* ---------- 物語文（narrative）の大きな窓 ----------
   原作は本文が 600 字を超えると大きな窓に出し、それ以下はメッセージ欄に流す。日本語は字数が英文の半分以下になるので、
   英語以外の字を 2.5 字として数える（全 narrative で英文と同じ判定になる）。英語だけの文は字数のまま */
static int __cdecl narr_len(BBString *s)
{
    int i, a = 0, n = 0;
    for (i = 0; i < s->length; i++) { if (s->buf[i] < 0x80) a++; else n++; }
    return n ? (2 * a + 5 * n) / 2 : s->length;
}
/* cmp dword [eax+8], 600 の代わり（eax は保つ） */
static __declspec(naked) void hk_NarrLen1(void)
{
    __asm {
        push eax
        push ecx
        push edx
        push eax
        call narr_len
        add esp, 4
        cmp eax, 0x258
        pop edx
        pop ecx
        pop eax
        ret
    }
}
/* mov eax, [eax+8]; cmp eax, 600 の代わり */
static __declspec(naked) void hk_NarrLen2(void)
{
    __asm {
        push ecx
        push edx
        push eax
        call narr_len
        add esp, 4
        pop edx
        pop ecx
        cmp eax, 0x258
        ret
    }
}
static void patch_call_n(uint32_t a, int n, void *fn)
{
    uint8_t b[16]; int i;
    b[0] = 0xe8; *(int32_t *)(b + 1) = (int32_t)((uint32_t)fn - (a + 5));
    for (i = 5; i < n; i++) b[i] = 0x90;
    wr(a, b, n);
}
static void patch_narrlen(void)
{
    uint32_t a = g_sig[S_NARRLEN1], b = g_sig[S_NARRLEN2];
    if (a && !memcmp((void *)a, "\x81\x78\x08\x58\x02\x00\x00", 7)) patch_call_n(a, 7, hk_NarrLen1); else a = 0;
    if (b && !memcmp((void *)b, "\x8b\x40\x08\x3d\x58\x02\x00\x00", 8)) patch_call_n(b, 8, hk_NarrLen2); else b = 0;
    logf("narrlen: %d %d", a != 0, b != 0);
}

/* 本・手紙の「続き」: 1 ページは 21 行なのに、原作は 先頭行+22 < 行数 のときだけ「続き」にする。
   行数がちょうど 21 の倍数+1 だと最後の 1 行が読めないので、+21 に直す（add eax, 16h → 15h） */
static void patch_narrpage(void)
{
    uint32_t a = g_sig[S_NARRPAGE];
    if (a && !memcmp((void *)a, "\x83\xc0\x16\x3b\x45", 5)) wr(a + 2, "\x15", 1); else a = 0;
    logf("narrpage: %d", a != 0);
}

static void patch_name_calls(void)
{
    static const int grp[] = { S_INSTRGRP1, S_INSTRGRP2 };
    int i, n = 0;
    if (g_mid) {
        if (g_sig[S_MIDSITE1]) patch_call(g_sig[S_MIDSITE1], FN_MID, hk_Mid);
        if (g_sig[S_MIDSITE2]) patch_call(g_sig[S_MIDSITE2], FN_MID, hk_Mid);
    }
    if (!g_instr) { logf("instr: not found"); return; }
    /* アイテム名の部分一致を調べる 2 つの関数: 関数の中の Instr 呼び出しを全部 */
    for (i = 0; i < 2; i++) {
        uint32_t lo, hi, a;
        if (!g_sig[grp[i]]) continue;
        func_range(g_sig[grp[i]], &lo, &hi);
        for (a = lo; a + 5 <= hi; a++) if (call_target(a) == g_instr) { patch_call(a, FN_INSTR, hk_Instr); n++; a += 4; }
    }
    logf("instr: %d sites", n);   /* Steam 1.05: 14 */
}

/* ---------- exe の文字列リテラル ---------- */
static int patch_literals(void)
{
    /* data セクションの静的 BBString を探し、辞書にあれば新しい文字列へ。参照は code セクションの即値を一括で書き換える */
    typedef struct { uint32_t from, to; } Pair;
    Pair *pairs = (Pair *)malloc(sizeof(Pair) * 4096); int np = 0, nref = 0;
    uint32_t a; static uint8_t tmp[65536];
    uint8_t *mark;
    for (a = DATA_LO; a + 12 < DATA_HI; a += 2) {
        BBString *s = (BBString *)a; int i, ok = 1; Ent *e;
        if (s->clas != STRCLS || s->refs != 0x7fffffff || s->length <= 0 || s->length > 30000) continue;
        if (a + 12 + 2 * s->length > DATA_HI) continue;
        /* 曲がった引用符など（U+2010-2027）は、辞書の英文と同じく下位バイトにして引く */
        for (i = 0; i < s->length; i++) {
            uint16_t c = s->buf[i];
            if (c > 0xff && !(c >= 0x2010 && c <= 0x2027)) { ok = 0; break; }
            tmp[i] = (uint8_t)c;
        }
        if (!ok) continue;
        e = map_get(&g_exe, tmp, s->length);
        if (!e || np >= 4096) continue;
        pairs[np].from = a; pairs[np].to = (uint32_t)e->jp; np++;
    }
    /* アドレス → 置換先の表（data 範囲を 2 バイト単位で引く） */
    mark = (uint8_t *)calloc((DATA_HI - DATA_LO) / 2 + 1, 1);
    {
        uint32_t *to = (uint32_t *)calloc((DATA_HI - DATA_LO) / 2 + 1, 4); int i;
        DWORD old;
        for (i = 0; i < np; i++) { mark[(pairs[i].from - DATA_LO) / 2] = 1; to[(pairs[i].from - DATA_LO) / 2] = pairs[i].to; }
        VirtualProtect((void *)CODE_LO, CODE_HI - CODE_LO, PAGE_EXECUTE_READWRITE, &old);
        for (a = CODE_LO; a + 4 <= CODE_HI; a++) {
            uint32_t v = *(uint32_t *)a;
            if (v >= DATA_LO && v < DATA_HI && !(v & 1) && mark[(v - DATA_LO) / 2]) {
                *(uint32_t *)a = to[(v - DATA_LO) / 2];
                nref++; a += 3;
            }
        }
        VirtualProtect((void *)CODE_LO, CODE_HI - CODE_LO, old, &old);
        /* グローバル変数の初期値として文字列を指しているもの（data 側、4 バイト境界） */
        VirtualProtect((void *)DATA_LO, DATA_HI - DATA_LO, PAGE_READWRITE, &old);
        for (a = DATA_LO; a + 4 <= DATA_HI; a += 4) {
            uint32_t v = *(uint32_t *)a;
            if (v >= DATA_LO && v < DATA_HI && !(v & 1) && mark[(v - DATA_LO) / 2]) { *(uint32_t *)a = to[(v - DATA_LO) / 2]; nref++; }
        }
        VirtualProtect((void *)DATA_LO, DATA_HI - DATA_LO, old, &old);
        free(to);
    }
    free(mark); free(pairs);
    logf("literals: %d strings, %d refs", np, nref);
    return np;
}

/* ---------- フォント ---------- */
static void *load_file(const char *name, int *n)
{
    char path[MAX_PATH]; HANDLE h; DWORD sz, rd; void *p;
    sprintf(path, "%s%s", g_dir, name);
    h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    sz = GetFileSize(h, 0);
    p = VirtualAlloc(0, sz + 16, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    ReadFile(h, p, sz, &rd, 0); CloseHandle(h);
    *n = (int)sz;
    return p;
}
static void patch_font(uint32_t call, const char *file)
{
    int n; uint8_t *p;
    if (*(uint8_t *)(call - 21) != 0xb8 || *(uint8_t *)(call - 16) != 0x2d || *(uint8_t *)(call - 10) != 0x68) {
        logf("font site %08x differs", call); return;
    }
    p = (uint8_t *)load_file(file, &n);
    if (!p) { logf("font %s missing", file); return; }
    wr32(call - 20, (uint32_t)p + n);
    wr32(call - 15, (uint32_t)p);
    wr32(call - 9, (uint32_t)p);
    logf("font %s (%d bytes) at %08x", file, n, call);
}
/* incbin の登録「mov eax,末尾 / sub eax,先頭 / push eax / push 先頭 / push 名前 / call」を探し、名前でフォントを見分ける */
static int bbs_eq(uint32_t a, const char *s)
{
    BBString *b = (BBString *)a; int i, n = (int)strlen(s);
    if (a < DATA_LO || a + 12 > DATA_HI || b->clas != STRCLS || b->length != n) return 0;
    for (i = 0; i < n; i++) if (b->buf[i] != (uint8_t)s[i]) return 0;
    return 1;
}
static void patch_fonts(void)
{
    static const struct { const char *name, *file; } t[] = {
        { "incbin/f1.ttf", "font_main.ttf" }, { "incbin/kelt.ttf", "font_title.ttf" }, { "incbin/celtic.ttf", "font_title.ttf" } };
    uint32_t a; int i, n = 0;
    for (a = CODE_LO; a + 26 <= CODE_HI; a++) {
        const uint8_t *c = (const uint8_t *)a;
        if (c[0] != 0xb8 || c[5] != 0x2d || c[10] != 0x50 || c[11] != 0x68 || c[16] != 0x68 || c[21] != 0xe8) continue;
        for (i = 0; i < 3; i++)
            if (bbs_eq(*(uint32_t *)(c + 17), t[i].name)) { patch_font(a + 21, t[i].file); n++; break; }
    }
    logf("fonts: %d", n);   /* 3 */
}

/* ---------- アドレスを求める ---------- */
static int section(const char *name, uint32_t *lo, uint32_t *hi)
{
    uint8_t *base = (uint8_t *)GetModuleHandleA(0);
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt); int i;
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, s++)
        if (!strncmp((char *)s->Name, name, 8)) { *lo = (uint32_t)base + s->VirtualAddress; *hi = *lo + s->Misc.VirtualSize; return 1; }
    return 0;
}
static int resolve(void)
{
    uint32_t lo, hi; int i;
    /* BlitzMax のコードは "code"、文字列リテラルは ".data"～"data" にある（Steam 版の .text は暗号化されているので使わない） */
    if (!section("code", &g_code_lo, &g_code_hi) || !section(".data", &g_data_lo, &hi) || !section("data", &lo, &g_data_hi)) {
        logf("sections not found"); return 0;
    }
    for (i = 0; i < S_COUNT; i++) g_sig[i] = sig_find(&g_sigs[i]);
    g_drawtext = g_sig[S_DRAWTEXT]; g_textwidth = g_sig[S_TEXTWIDTH]; g_loadfont = g_sig[S_LOADFONT]; g_pakcreate = g_sig[S_PAKCREATE];
    g_readline = g_sig[S_READLINE]; g_writeline = g_sig[S_WRITELINE]; g_readstr = g_sig[S_READSTR]; g_writestr = g_sig[S_WRITESTR];
    g_dialog = g_sig[S_DIALOG]; g_readstream = g_sig[S_READSTREAM]; g_mid = g_sig[S_MID]; g_line = g_sig[S_LINE];
    g_fromshorts = call_target(g_sig[S_CALL_FROMSHORTS]);
    g_slice = call_target(g_sig[S_SLICEHOT1]);
    g_instr = call_target(g_sig[S_INSTRGRP1]);
    /* ReadLine がパターンで見つからないとき: TStream 系のメソッド表は ReadLine, WriteLine, ReadString, WriteString の順に並ぶ */
    if (!g_readline && g_writeline && g_readstr && g_writestr) {
        uint32_t a;
        for (a = g_data_lo + 4; a + 12 <= g_data_hi; a += 4) {
            uint32_t *v = (uint32_t *)a;
            if (v[0] == g_writeline && v[1] == g_readstr && v[2] == g_writestr) {
                uint32_t r = v[-1];
                if (r >= g_code_lo && r + 3 <= g_code_hi && !memcmp((void *)r, "\x55\x89\xe5", 3)) { g_readline = r; logf("readline from vtable %08x", a - 4); }
                break;
            }
        }
    }
    /* データ: ReadLine の頭の mov edi, bbEmptyString（なければ Mid の頭の mov eax, bbEmptyString）/ 空文字列の先頭はクラス /
       PakCreate +3d の cmp eax, bbNullObject */
    if (g_readline && *(uint8_t *)(g_readline + 12) == 0xbf) g_bbempty = *(uint32_t *)(g_readline + 13);
    if (!g_bbempty && g_mid && *(uint8_t *)(g_mid + 0x12) == 0xb8) g_bbempty = *(uint32_t *)(g_mid + 0x13);
    if (g_bbempty >= g_data_lo && g_bbempty + 12 <= g_data_hi && ((BBString *)g_bbempty)->length == 0) g_strcls = *(uint32_t *)g_bbempty;
    if (g_strcls && (g_strcls < g_data_lo || g_strcls >= g_data_hi)) g_strcls = 0;
    if (g_pakcreate && *(uint8_t *)(g_pakcreate + 0x3d) == 0x3d) g_bbnull = *(uint32_t *)(g_pakcreate + 0x3e);
    logf("code %08x-%08x data %08x-%08x", g_code_lo, g_code_hi, g_data_lo, g_data_hi);
    for (i = 0; i < S_COUNT; i++) logf("  %-16s %08x", g_sigs[i].name, g_sig[i]);
    logf("  fromshorts %08x slice %08x instr %08x strcls %08x empty %08x null %08x",
        g_fromshorts, g_slice, g_instr, g_strcls, g_bbempty, g_bbnull);
    /* 文字列の作成・描画・読み書きが揃わなければ何もしない（英語のまま） */
    return g_strcls && g_bbempty && g_bbnull && g_fromshorts && g_drawtext && g_textwidth &&
        g_readline && g_writeline && g_readstr && g_writestr;
}

#ifdef ESCJP_TEST
/* テスト用の画面撮り: ウインドウがほかの窓に隠れていても撮れるよう、SwapBuffers の直前に裏画面を読む。
   Eschalon_JP\shot.req に出力先のパスを書くと、次のフレームを PNG に書いて req を消す（OpenGL 描画のとき） */
int test_write_png(const char *fn, const uint8_t *px, int w, int h, int ch);
typedef BOOL (WINAPI *Swap_t)(HDC);
static Swap_t o_Swap;
static BOOL WINAPI hk_Swap(HDC dc)
{
    char req[MAX_PATH], out[MAX_PATH]; FILE *f; int n;
    sprintf(req, "%sshot.req", g_dir);
    if ((f = fopen(req, "rb")) != 0) {
        typedef void (WINAPI *RP_t)(int, int, int, int, unsigned, unsigned, void *);
        typedef void (WINAPI *RB_t)(unsigned);
        typedef void (WINAPI *PS_t)(unsigned, int);
        HMODULE gl = GetModuleHandleA("opengl32.dll");
        RP_t rp = gl ? (RP_t)GetProcAddress(gl, "glReadPixels") : 0;
        RB_t rb = gl ? (RB_t)GetProcAddress(gl, "glReadBuffer") : 0;
        PS_t ps = gl ? (PS_t)GetProcAddress(gl, "glPixelStorei") : 0;
        RECT rc; int w, h, y; uint8_t *px, *fl;
        n = (int)fread(out, 1, MAX_PATH - 1, f); fclose(f);
        while (n > 0 && (out[n - 1] == '\r' || out[n - 1] == '\n' || out[n - 1] == ' ')) n--;
        out[n] = 0;
        GetClientRect(WindowFromDC(dc), &rc); w = rc.right; h = rc.bottom;
        if (rp && rb && ps && w > 0 && h > 0) {
            px = (uint8_t *)malloc(w * h * 3); fl = (uint8_t *)malloc(w * h * 3);
            rb(0x0405); ps(0x0d05, 1);                   /* GL_BACK, GL_PACK_ALIGNMENT */
            rp(0, 0, w, h, 0x1907, 0x1401, px);          /* GL_RGB, GL_UNSIGNED_BYTE */
            for (y = 0; y < h; y++) memcpy(fl + y * w * 3, px + (h - 1 - y) * w * 3, w * 3);
            test_write_png(out, fl, w, h, 3);
            free(px); free(fl);
        }
        DeleteFileA(req);
    }
    return o_Swap(dc);
}
static void hook_swap(void)
{
    /* gdi32!SwapBuffers は遅延読み込みの中継（jmp [imp]）なので、実体の gdi32full 側の頭をフックする */
    HMODULE m = LoadLibraryA("gdi32full.dll");
    uint8_t *p = m ? (uint8_t *)GetProcAddress(m, "SwapBuffers") : 0;
    if (!p) p = (uint8_t *)GetProcAddress(LoadLibraryA("gdi32.dll"), "SwapBuffers");
    if (!p) return;
    logf("SwapBuffers %p: %02x %02x %02x %02x %02x %02x %02x %02x", p, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
    if (!memcmp(p, "\x8b\xff\x55\x8b\xec", 5)) {
        o_Swap = (Swap_t)hook((uint32_t)p, 5, "\x8b\xff\x55\x8b\xec", hk_Swap);
    } else logf("SwapBuffers: unknown prologue");
}
#endif

static void init(HMODULE mod)
{
    char *s;
    GetModuleFileNameA(mod, g_dir, MAX_PATH);
    s = strrchr(g_dir, '\\'); if (s) s[1] = 0;
    strcat(g_dir, "Eschalon_JP\\");
    if (GetFileAttributesA(g_dir) == INVALID_FILE_ATTRIBUTES) return;   /* フォルダがなければ英語のまま */
#ifdef ESCJP_TEST
    {
        char lp[MAX_PATH]; sprintf(lp, "%slog.txt", g_dir); g_log = fopen(lp, "w");
        sprintf(lp, "%sdrawn.txt", g_dir); g_drawn = fopen(lp, "w");
    }
#endif
    if (!resolve()) { logf("resolve failed: English"); return; }
    map_init(&g_data); map_init(&g_exe);
    g_rev = (Rev **)calloc(g_nrev, sizeof(Rev *));
    load_text();
    patch_literals();
    patch_name_calls();
    patch_dialog();
    patch_narrlen();
    patch_narrpage();
    if (g_sig[S_PLAYSFX]) o_PlaySfx = (PlaySfx_t)hook(g_sig[S_PLAYSFX], 6, "\x55\x89\xe5\x53\x56\x57", hk_PlaySfx);
    o_DrawText = (DrawText_t)hook(A_DRAWTEXT, 6, "\x55\x89\xe5\x8b\x55\x08", hk_DrawText);
    o_TextWidth = (TextWidth_t)hook(A_TEXTWIDTH, 6, "\x55\x89\xe5\x83\xec\x0c", hk_TextWidth);
    if (A_LOADFONT) o_LoadFont = (LoadFont_t)hook(A_LOADFONT, 6, "\x55\x89\xe5\x8b\x4d\x08", hk_LoadFont);
    if (A_PAKCREATE && FN_READSTREAM) o_PakCreate = (PakCreate_t)hook(A_PAKCREATE, 6, "\x55\x89\xe5\x53\x56\x57", hk_PakCreate);
    /* 4 つとも丸ごと置き換える（元の処理は呼ばない）ので、関数の頭であることだけ確かめる */
    if (!memcmp((void *)A_READLINE, "\x55\x89\xe5", 3)) jmp_to(A_READLINE, hk_ReadLine);
    if (!memcmp((void *)A_WRITELINE, "\x55\x89\xe5", 3)) jmp_to(A_WRITELINE, hk_WriteLine);
    if (!memcmp((void *)A_READSTR, "\x55\x89\xe5", 3)) jmp_to(A_READSTR, hk_ReadString);
    if (!memcmp((void *)A_WRITESTR, "\x55\x89\xe5", 3)) jmp_to(A_WRITESTR, hk_WriteString);
    patch_fonts();
#ifdef ESCJP_TEST
    hook_swap();
#endif
    logf("init done");
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        proxy_init();
        init(h);
    }
    return TRUE;
}
