/* 検索式フックのパターン（tools/mksig.py が Steam 版 1.05 の code セクションから作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離 */
typedef struct { const char *name, *pat; int off; } Sig;
static const Sig g_sigs[] = {
    { "DRAWTEXT", "55 89 e5 8b 55 08 d9 45 0c d9 45 10 a1 ?? ?? ??", 0 },   /* Steam 004788d4 */
    { "TEXTWIDTH", "55 89 e5 83 ec 0c 53 56 57 8b 7d 08 be 00 00 00", 0 },   /* Steam 004790e6 */
    { "LOADFONT", "55 89 e5 8b 4d 08 8b 55 0c 8b 45 10 50 52 51 ff 15 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 53 8b 5d 08 81 fb ??", 0 },   /* Steam 0047906c */
    { "PAKCREATE", "55 89 e5 53 56 57 8b 75 08 8b 45 10 8b 7d 14 8b 5d 1c ff 76 10 50 e8 ?? ?? ?? ?? 83 c4 08 83 f8 00 0f 94 c0 0f b6 c0 83 f8 00 74 09 83 fb 00 0f 94 c0 0f b6 c0 83 f8 00 74 0e 8b 46 0c 3d ?? ?? ?? ?? 0f 95", 0 },   /* Steam 0048d2f4 */
    { "READLINE", "55 89 e5 83 ec 08 53 56 57 8b 75 08 bf ?? ?? ??", 0 },   /* Steam 0046e70d */
    { "WRITELINE", "55 89 e5 83 ec 04 53 56 57 8b 75 08 8b 5d 0c 53", 0 },   /* Steam 0046e7e4 */
    { "READSTR", "55 89 e5 83 ec 04 53 56 8b 5d 08 8b 75 0c 56 68", 0 },   /* Steam 0046e868 */
    { "WRITESTR", "55 89 e5 53 56 57 8b 7d 08 8b 75 0c 56 e8 ?? ??", 0 },   /* Steam 0046e8b0 */
    { "DIALOG", "55 89 e5 83 ec 4c 53 56 57 e8 ?? ?? ?? ?? a1 ??", 0 },   /* Steam 004c4982 */
    { "READSTREAM", "55 89 e5 8b ?? ?? ?? ?? 6a 01 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 ?? ?? ?? ?? 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 50 8b 00 ff 50 44 83 c4", 0 },   /* Steam 004721af */
    { "MID", "55 89 e5 53 8b 4d 08 8b 55 0c 8b 45 10 3b 51 08", 0 },   /* Steam 0048f598 */
    { "LINE", "55 89 e5 53 8b 5d 18 a1 ?? ?? ?? ?? d9 45 0c 8b", 0 },   /* Steam 004786fe */
    { "CALL_FROMSHORTS", "83 c4 04 83 f8 00 74 92 56 8b 45 fc 8d 40 18 50 e8 ?? ?? ?? ?? 83 c4 08 eb 00 5f 5e 5b 89 ec 5d", 16 },   /* Steam 004862e6 */
    { "SLICEHOT1", "e8 ?? ?? ?? ?? 83 c4 0c 89 45 dc ff 75 dc e8 ??", 0 },   /* Steam 004c4ae9 */
    { "MIDSITE1", "e8 ?? ?? ?? ?? 83 c4 0c 89 c6 bb 00 00 00 00 bf", 0 },   /* Steam 004c9ae7 */
    { "MIDSITE2", "e8 ?? ?? ?? ?? 83 c4 0c 89 c3 6a 05 68 ?? ?? ??", 0 },   /* Steam 004cd7de */
    { "INSTRGRP1", "0f 85 ?? ?? ?? ?? bb ?? ?? ?? ?? ?? ?? 68 ?? ?? ?? ?? a1 ?? ?? ?? ?? 8b 80 48 01 00 00 ff 70 0c e8 ?? ?? ?? ?? ?? ?? 0c 83 f8 ff 7e 05 bb ?? ??", 32 },   /* Steam 004b4382 */
    { "INSTRGRP2", "e8 ?? ?? ?? ?? 83 c4 0c 83 f8 ff 7e 05 bf 02 00", 0 },   /* Steam 004dd7db */
    { "NARRLEN1", "81 78 08 58 02 00 00 7e 21 6a ff 68 ?? ?? ?? ??", 0 },   /* Steam 004c6bd4 */
    { "NARRLEN2", "8b 40 08 3d 58 02 00 00 0f 9f c0 0f b6 c0 83 f8", 0 },   /* Steam 004c6c3d */
    { "NARRPAGE", "83 c0 16 3b 45 d4 7d 07 bb ?? ?? ?? ?? eb 05 bb", 0 },   /* Steam 004c6f7f */
    { "PLAYSFX", "55 89 e5 53 56 57 8b 1d ?? ?? ?? ?? 89 d8 50 8b 00 ff 90 8c 00 00 00 83 c4 04 89 c7 eb 50 89 f8", 0 },   /* Steam 004d26b6 */
};
enum { S_DRAWTEXT, S_TEXTWIDTH, S_LOADFONT, S_PAKCREATE, S_READLINE, S_WRITELINE, S_READSTR, S_WRITESTR, S_DIALOG, S_READSTREAM, S_MID, S_LINE, S_CALL_FROMSHORTS, S_SLICEHOT1, S_MIDSITE1, S_MIDSITE2, S_INSTRGRP1, S_INSTRGRP2, S_NARRLEN1, S_NARRLEN2, S_NARRPAGE, S_PLAYSFX, S_COUNT };
