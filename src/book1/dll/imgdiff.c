/* 画像の差分: Eschalon_JP\gfx\<名前>.png は原作の画像との XOR 差分。
 * gfx.pak から原作の画像を読み、差分をかけて日本語の画像を作り、PNG にして書き出す。 */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "stb_image.h"

static uint8_t *g_pidx;   /* gfx.pak の目次（展開済み） */
static int g_pn;
static uint32_t g_pbase;
static char g_pak[MAX_PATH];

static int pak_open(const char *gamedir)
{
    FILE *f; uint8_t h[20]; uint8_t *c; uint32_t n, csz, usz; int ol;
    if (g_pidx) return 1;
    sprintf(g_pak, "%sgfx.pak", gamedir);
    f = fopen(g_pak, "rb");
    if (!f) return 0;
    if (fread(h, 1, 20, f) != 20) { fclose(f); return 0; }
    memcpy(&n, h + 8, 4); memcpy(&csz, h + 12, 4); memcpy(&usz, h + 16, 4);
    c = (uint8_t *)malloc(csz);
    if (!c || fread(c, 1, csz, f) != csz) { free(c); fclose(f); return 0; }
    fclose(f);
    g_pidx = (uint8_t *)stbi_zlib_decode_malloc_guesssize_headerflag((char *)c, csz, usz, &ol, 1);
    free(c);
    if (!g_pidx || ol < (int)(n * 272)) { g_pidx = 0; return 0; }
    g_pn = n; g_pbase = 20 + csz;
    return 1;
}

static uint8_t *pak_read(const char *name, int *len)
{
    int i; FILE *f; uint32_t c, off, u, fl; uint8_t *raw, *out;
    for (i = 0; i < g_pn; i++) {
        uint8_t *e = g_pidx + i * 272;
        if (_stricmp((char *)e + 16, name)) continue;
        memcpy(&c, e, 4); memcpy(&off, e + 4, 4); memcpy(&u, e + 8, 4); memcpy(&fl, e + 12, 4);
        f = fopen(g_pak, "rb");
        if (!f) return 0;
        raw = (uint8_t *)malloc(c);
        fseek(f, g_pbase + off, SEEK_SET);
        if (!raw || fread(raw, 1, c, f) != c) { free(raw); fclose(f); return 0; }
        fclose(f);
        if (fl != 2) { *len = c; return raw; }
        out = (uint8_t *)stbi_zlib_decode_malloc_guesssize_headerflag((char *)raw, c, u, len, 1);
        free(raw);
        return out;
    }
    return 0;
}

static uint32_t crc_tab[256];
static uint32_t crc(uint32_t c, const uint8_t *p, int n)
{
    int i, k;
    if (!crc_tab[1]) for (i = 0; i < 256; i++) { uint32_t v = i; for (k = 0; k < 8; k++) v = v & 1 ? 0xedb88320 ^ (v >> 1) : v >> 1; crc_tab[i] = v; }
    c ^= 0xffffffff;
    while (n--) c = crc_tab[(c ^ *p++) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffff;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *t, const uint8_t *d, int n)
{
    uint8_t b[4]; uint32_t c;
    be32(b, n); fwrite(b, 1, 4, f);
    fwrite(t, 1, 4, f); if (n) fwrite(d, 1, n, f);
    c = crc(0, (const uint8_t *)t, 4); c = crc(c, d, n);
    be32(b, c); fwrite(b, 1, 4, f);
}
/* 無圧縮の deflate で PNG を書く */
static int write_png(const char *fn, const uint8_t *px, int w, int h, int ch)
{
    FILE *f = fopen(fn, "wb");
    int rowb = w * ch + 1, raw = rowb * h, nblk = (raw + 65534) / 65535, i, o = 0, y;
    uint8_t ihdr[13], *z, *r; uint32_t a = 1, b = 0;
    if (!f) return 0;
    r = (uint8_t *)malloc(raw);
    z = (uint8_t *)malloc(raw + nblk * 5 + 6);
    for (y = 0; y < h; y++) { r[y * rowb] = 0; memcpy(r + y * rowb + 1, px + y * w * ch, w * ch); }
    for (i = 0; i < raw; i++) { a = (a + r[i]) % 65521; b = (b + a) % 65521; }
    z[o++] = 0x78; z[o++] = 0x01;
    for (i = 0; i < raw; i += 65535) {
        int n = raw - i > 65535 ? 65535 : raw - i;
        z[o++] = i + n >= raw; z[o++] = n & 0xff; z[o++] = n >> 8; z[o++] = ~n & 0xff; z[o++] = (~n >> 8) & 0xff;
        memcpy(z + o, r + i, n); o += n;
    }
    be32(z + o, (b << 16) | a); o += 4;
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    be32(ihdr, w); be32(ihdr + 4, h); ihdr[8] = 8; ihdr[9] = ch == 4 ? 6 : 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, o);
    chunk(f, "IEND", 0, 0);
    free(r); free(z);
    return fclose(f) == 0;
}

#ifdef ESCJP_TEST
int test_write_png(const char *fn, const uint8_t *px, int w, int h, int ch) { return write_png(fn, px, w, h, ch); }
#endif

/* diff: 差分 PNG のパス、name: gfx.pak の中の名前、out: 書き出し先。できたら 1 */
int imgdiff_build(const char *gamedir, const char *diff, const char *name, const char *out)
{
    int len, dlen, w, h, ch, w2, h2, ch2, i, ok = 0; uint8_t *src, *dd, *a = 0, *d = 0; FILE *f;
    if (!pak_open(gamedir)) return 0;
    src = pak_read(name, &len);
    if (!src) return 0;
    f = fopen(diff, "rb");
    if (!f) { free(src); return 0; }
    fseek(f, 0, SEEK_END); dlen = ftell(f); fseek(f, 0, SEEK_SET);
    dd = (uint8_t *)malloc(dlen);
    if (dd && fread(dd, 1, dlen, f) == (size_t)dlen) {
        stbi_info_from_memory(src, len, &w, &h, &ch);
        if (ch != 3) ch = 4;
        a = stbi_load_from_memory(src, len, &w, &h, &ch2, ch);
        d = stbi_load_from_memory(dd, dlen, &w2, &h2, &ch2, ch);
        if (a && d && w == w2 && h == h2) {
            for (i = 0; i < w * h * ch; i++) a[i] ^= d[i];
            ok = write_png(out, a, w, h, ch);
        }
    }
    fclose(f);
    free(src); free(dd);
    if (a) stbi_image_free(a);
    if (d) stbi_image_free(d);
    return ok;
}
