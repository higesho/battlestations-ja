/* tools/mksig.py が作る。手で直さない */
#pragma once
typedef struct { const char *name, *pat; } Sig;
enum { S_SETTEXT, S_GLYPH, S_KEY, S_COUNT };
#ifdef SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "SETTEXT", "6a ff 68 ?? ?? ?? ?? 64 a1 00 00 00 00 50 64 89 25 00 00 00 00 83 ec 1c 55 56 8b f1 e8 ?? ?? ?? ?? 8b 44 24 34" },
    { "GLYPH", "66 8b 44 24 04 83 ec 08 66 3d 20 00 56 8b f1 74 63 66 3d 0a 00" },
    { "KEY", "8a 04 29 32 82 ?? ?? ?? ?? 83 c7 01 3b 7c 24 10 88 44 3b ff 7c 86" },
};
#endif
