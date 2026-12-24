/* tools/mksig.py が作る。手で直さない */
#pragma once
typedef struct { const char *name, *pat; } Sig;
enum { S_SETTEXT, S_GLYPH, S_SETOBJ, S_LUALOAD, S_COUNT };
#ifdef SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "SETTEXT", "6a ff 68 ?? ?? ?? ?? 64 a1 00 00 00 00 50 64 89 25 00 00 00 00 83 ec 44 53 33 db 55" },
    { "GLYPH", "66 8b 44 24 04 83 ec 08 66 3d 20 00 56 8b f1 74 63 66 3d 0a 00 74 5d 66 3d 0d 00" },
    { "SETOBJ", "51 b9 ?? ?? ?? ?? c7 44 24 2c 00 00 00 00 e8 ?? ?? ?? ?? 8b 46 2c 85 c0 74 10 50 e8 ?? ?? ?? ?? 83 c4 04 c7 46 2c 00 00 00 00" },
    { "LUALOAD", "8b 44 24 08 83 ec 14 85 c0 56 8b f1 75 05 b8 ?? ?? ?? ?? 50 8b 44 24 20 50 8d 4c 24 0c" },
};
/* 1 バイトの書き換え: 署名の先頭からの位置, 元, 新 */
typedef struct { Sig s; int off; unsigned char from, to; } Patch;
static const Patch g_pat[] = {
    { { "SUBDEF_RESET", "c6 41 08 00 c6 41 09 01 c3 cc cc cc cc cc cc cc b0 01 88 41 3a 88 41 3b" }, 3, 0x00, 0x01 },
    { { "SUBDEF_LOAD", "83 ec 08 8b c4 c7 00 03 00 00 00 c6 40 04 00 83 ec 08 8b c4 c7 00 03 00 00 00 8d 4f 08" }, 14, 0x00, 0x01 },
    { { "SUBDEF_SAVE", "8a 46 08 8d 4c 24 20 bd 03 00 00 00 51 8d 4c 24 14 89 6c 24 24 c6 44 24 28 00" }, 25, 0x00, 0x01 },
    { { "SUBDEF_NEW", "88 48 08 88 50 09 88 48 0a 88 48 0b 89 48 68 c7 40 0c 80 02 00 00 c7 40 10 e0 01 00 00" }, 1, 0x48, 0x50 },
    { { "MOVSUB_ENG", "80 7f 11 00 74 2a 8b 0d ?? ?? ?? ?? 68 ?? ?? ?? ?? 83 c1 20 e8 ?? ?? ?? ?? 84 c0 74 13 8b 8e 98 00 00 00 55" }, 4, 0x74, 0xeb },
};
#endif
