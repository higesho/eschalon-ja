/* 画像の差分: Eschalon_JP\gfx\<名前>.png は原作の画像との XOR 差分。
 * ゲームが datapak から読んだ原作の画像に差分をかけて日本語の画像を作り、PNG にして書き出す。 */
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
/* 原作の PNG（メモリ上）に差分 PNG（XOR）をかけて out に書く。Book II は datapak（暗号化 zip）からゲームの
   ストリームで読んだものを渡す */
int imgdiff_build_mem(const uint8_t *src, int len, const char *diff, const char *out)
{
    int dlen, w, h, ch, w2, h2, ch2, i, ok = 0; uint8_t *dd, *a = 0, *d = 0; FILE *f;
    f = fopen(diff, "rb");
    if (!f) return 0;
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
    free(dd);
    if (a) stbi_image_free(a);
    if (d) stbi_image_free(d);
    return ok;
}
