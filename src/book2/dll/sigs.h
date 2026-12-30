/* 検索式フックのパターン（tools/mksig.py が Steam 版 1.05 の book_2.exe の code セクションから作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離 */
typedef struct { const char *name, *pat; int off; } Sig;
static const Sig g_sigs[] = {
    { "DRAWTEXT", "55 89 e5 8b 55 08 d9 45 0c d9 45 10 a1 ?? ?? ??", 0 },   /* Steam 004e25f2 */
    { "TEXTWIDTH", "55 89 e5 83 ec 0c 53 56 57 8b 7d 08 be 00 00 00", 0 },   /* Steam 004e3147 */
    { "LOADFONT", "55 89 e5 8b 4d 08 8b 55 0c 8b 45 10 50 52 51 ff 15 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 53 8b 5d 08 81 fb ??", 0 },   /* Steam 004e30cd */
    { "READLINE", "55 89 e5 83 ec 08 53 56 8b ?? ?? ?? ?? 04 00 00", 0 },   /* Steam 004cdaa9 */
    { "WRITELINE", "55 89 e5 83 ec 04 53 56 57 8b 75 08 8b 5d 0c 53", 0 },   /* Steam 004cdb75 */
    { "READSTR", "55 89 e5 83 ec 04 53 56 8b 5d 08 8b 75 0c 56 68", 0 },   /* Steam 004cdbf9 */
    { "WRITESTR", "55 89 e5 53 56 57 8b 7d 08 8b 75 0c 56 e8 ?? ??", 0 },   /* Steam 004cdc41 */
    { "READSTREAM", "55 89 e5 8b ?? ?? ?? ?? 6a 01 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 ?? ?? ?? ?? 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 50 8b 00 ff 50 44 83 c4", 0 },   /* Steam 004d51f3 */
    { "LOADTEXT", "55 89 e5 83 ec 10 53 56 57 8b 45 08 50 e8 ?? ??", 0 },   /* Steam 004d2b8d */
    { "DIALOG", "55 89 e5 83 ec 48 53 56 57 e8 ?? ?? ?? ?? a1 ??", 0 },   /* Steam 005537b3 */
    { "LINE", "55 89 e5 53 8b 5d 18 a1 ?? ?? ?? ?? d9 45 0c 8b", 0 },   /* Steam 004e2422 */
    { "CALL_FROMSHORTS", "08 8b 45 fc 8d 40 18 50 e8 ?? ?? ?? ?? 83 c4 08 eb 00 5b 89 ec 5d c3 55", 8 },   /* Steam 004f7f0b */
    { "CALL_CONTAINS", "89 c3 68 ?? ?? ?? ?? 53 e8 ?? ?? ?? ?? 83 c4 08 83 f8 00 74 1f 68 ?? ??", 8 },   /* Steam 004fd5ad */
    { "SLICEHOT1", "e8 ?? ?? ?? ?? 83 c4 0c 89 45 c0 ff 75 c0 e8 ??", 0 },   /* Steam 005538b1 */
    { "REPLACESITE", "?? ?? 8b 45 08 ff 70 0c e8 ?? ?? ?? ?? 83 c4 0c 89 c3 53 e8 ?? ?? ?? ??", 8 },   /* Steam 0057617d */
    { "TIPDRAW", "e8 ?? ?? ?? ?? 83 c4 0c 89 f0 83 c0 01 50 56 8b", 0 },   /* Steam 005534fe */
    { "TIPWIDTH", "e8 ?? ?? ?? ?? 83 c4 04 01 c7 83 c6 01 3b 75 fc", 0 },   /* Steam 0055351d */
    { "PLAYSFX", "55 89 e5 83 ec 08 53 56 57 8b 7d 08 57 e8 ?? ??", 0 },   /* Steam 00569460 */
    { "FINDGRP1", "f8 02 0f 94 c0 0f b6 c0 83 f8 00 0f 84 ?? ?? ?? ?? bb ?? ?? ?? ?? ?? ??", 8 },   /* Steam 0053ee48 */
    { "FINDGRP2", "e8 ?? ?? ?? ?? 83 c4 0c 83 f8 ff 7e 05 bf 02 00", 0 },   /* Steam 00572429 */
    { "FINDDEMON", "e8 ?? ?? ?? ?? 83 c4 0c 83 f8 ff 7e 05 bb 01 00", 0 },   /* Steam 0052b5e6 */
};
enum { S_DRAWTEXT, S_TEXTWIDTH, S_LOADFONT, S_READLINE, S_WRITELINE, S_READSTR, S_WRITESTR, S_READSTREAM, S_LOADTEXT, S_DIALOG, S_LINE, S_CALL_FROMSHORTS, S_CALL_CONTAINS, S_SLICEHOT1, S_REPLACESITE, S_TIPDRAW, S_TIPWIDTH, S_PLAYSFX, S_FINDGRP1, S_FINDGRP2, S_FINDDEMON, S_COUNT };
