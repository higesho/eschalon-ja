/* 検索式フックのパターン（tools/mksig.py が Steam 版 1.021 の code セクションから作る。手で直さない）
   pat: 伏せ字付きバイト列、off: 一致位置から目的の位置までの距離 */
typedef struct { const char *name, *pat; int off; } Sig;
static const Sig g_sigs[] = {
    { "DRAWTEXT", "55 89 e5 8b 55 08 d9 45 0c d9 45 10 a1 ?? ?? ??", 0 },   /* Steam 00575a4a */
    { "TEXTWIDTH", "55 89 e5 83 ec 0c 53 56 57 8b 7d 08 be 00 00 00", 0 },   /* Steam 0057659f */
    { "LOADFONT", "55 89 e5 8b 4d 08 8b 55 0c 8b 45 10 50 52 51 ff 15 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 53 8b 5d 08 81 fb ??", 0 },   /* Steam 00576525 */
    { "READLINE", "55 89 e5 83 ec 08 53 56 8b ?? ?? ?? ?? 04 00 00", 0 },   /* Steam 0058b7c9 */
    { "WRITELINE", "55 89 e5 83 ec 04 53 56 57 8b 75 08 8b 5d 0c 53", 0 },   /* Steam 0058b895 */
    { "READSTR", "55 89 e5 83 ec 04 53 56 8b 5d 08 8b 75 ?? ?? ??", 0 },   /* Steam 0058b919 */
    { "WRITESTR", "55 89 e5 53 56 57 8b 7d 08 8b 75 0c 56 e8 ?? ?? ?? ?? 83 c4 04 89 c3 89 f8 ff 76 08 53 50 8b 00 ff 50 54 83 c4 0c 53 e8 ?? ?? ?? ?? 83 c4 04 b8 00 00 00 00 eb 00 5f 5e 5b 89 ec 5d c3 55 89 e5 68 ?? ?? ?? ?? e8 ?? ?? ?? ?? 83 c4 04 b8 ?? ?? ?? ?? eb 00", 0 },   /* Steam 0058b961 */
    { "READSTREAM", "55 89 e5 8b ?? ?? ?? ?? 6a 01 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 ?? ?? ?? ?? 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 50 8b 00 ff 50 44 83 c4", 0 },   /* Steam 00585f6f */
    { "READSTREAM2", "55 89 e5 8b ?? ?? ?? ?? 6a 01 50 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 ?? ?? ?? ?? 50 e8 ?? ?? ?? ?? ?? c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 50 8b 00 ff 50 30 83 c4", 0 },   /* Steam 0058c18f */
    { "LOADTEXT", "55 89 e5 83 ec 10 53 56 57 8b 45 08 50 ?? ?? ??", 0 },   /* Steam 00587a15 */
    { "DIALOG", "55 89 e5 83 ec 48 53 56 57 e8 ?? ?? ?? ?? ?? ??", 0 },   /* Steam 00531f8d */
    { "LINE", "55 89 e5 53 8b 5d 18 a1 ?? ?? ?? ?? d9 45 0c 8b", 0 },   /* Steam 0057587a */
    { "REPLACE", "55 89 e5 8b 4d 08 8b 55 0c 8b 45 10 50 52 51 e8 ?? ?? ?? ?? 83 c4 0c eb 00 89 ec 5d c3 55 89 e5 8b 45 08 50", 0 },   /* Steam 00561d5b */
    { "CALL_FROMSHORTS", "50 8b 45 fc 8d 40 18 50 e8 ?? ?? ?? ?? 83 c4 08 eb 07 b8 ?? ?? ?? ?? eb", 8 },   /* Steam 0055f4d0 */
    { "CALL_CONTAINS", "f8 89 c3 e9 ?? ?? ?? ?? 68 ?? ?? ?? ?? ff 76 10 e8 ?? ?? ?? ?? 83 c4 08 83 f8 00 74 05 bb 01 00", 16 },   /* Steam 004d9875 */
    { "CALL_SLICE", "e8 ?? ?? ?? ?? 83 c4 0c 89 45 c0 ff 75 c0 e8 ??", 0 },   /* Steam 0053208b */
    { "TIPDRAW", "e8 ?? ?? ?? ?? 83 c4 0c 89 f8 83 c0 01 50 57 8b", 0 },   /* Steam 00531ccd */
    { "TIPWIDTH", "e8 ?? ?? ?? ?? 83 c4 04 01 45 f8 83 c7 01 3b 7d", 0 },   /* Steam 00531cef */
    { "REPLACENAME", "?? ?? 8b 45 08 ff 70 0c e8 ?? ?? ?? ?? 83 c4 0c 89 c3 53 e8 ?? ?? ?? ??", 8 },   /* Steam 00558cc8 */
    { "PLAYSFX", "55 89 e5 83 ec 08 53 56 57 8b 75 08 56 e8 ?? ??", 0 },   /* Steam 0054a2e1 */
    { "FINDGRP1", "f8 02 0f 94 c0 0f b6 c0 83 f8 00 0f 84 ?? ?? ?? ?? bb ?? ?? ?? ?? ?? ??", 8 },   /* Steam 0051afad */
    { "FINDGRP2", "e8 ?? ?? ?? ?? 83 c4 0c 83 f8 ff 7e 05 bf 02 00", 0 },   /* Steam 00554fd8 */
    { "FINDDEMON", "e8 ?? ?? ?? ?? 83 c4 0c 83 f8 ff 7e 05 bb 01 00", 0 },   /* Steam 005059db */
};
enum { S_DRAWTEXT, S_TEXTWIDTH, S_LOADFONT, S_READLINE, S_WRITELINE, S_READSTR, S_WRITESTR, S_READSTREAM, S_READSTREAM2, S_LOADTEXT, S_DIALOG, S_LINE, S_REPLACE, S_CALL_FROMSHORTS, S_CALL_CONTAINS, S_CALL_SLICE, S_TIPDRAW, S_TIPWIDTH, S_REPLACENAME, S_PLAYSFX, S_FINDGRP1, S_FINDGRP2, S_FINDDEMON, S_COUNT };
