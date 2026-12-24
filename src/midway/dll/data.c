/* 代わりに読ませるファイルを作る。どれも一時ファイルで、ゲームが閉じると消える
 *  lockjp\english.lan       ← text.tsv（鍵 TAB 訳）から作る。追加ミッションの文章もこの 1 本に入れる
 *  fonts\batang2_24.dat/tga ← ゲームの字形に font.bin の日本語の字形を足す */
#include "bmjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int data_ok(void)
{
    char q[MAX_PATH]; static const char *f[] = { "text.tsv", "font.bin" }; int i;
    for (i = 0; i < 2; i++) { sprintf(q, "%s%s", g_dir, f[i]); if (GetFileAttributesA(q) == INVALID_FILE_ATTRIBUTES) return 0; }
    return 1;
}
static HANDLE temp_file(const void *a, DWORD na, const void *b, DWORD nb)
{
    char d[MAX_PATH], q[MAX_PATH + 40]; HANDLE h; DWORD k; static LONG no;
    GetTempPathA(MAX_PATH, d); sprintf(q, "%sbmjp_%lu_%ld.tmp", d, GetCurrentProcessId(), InterlockedIncrement(&no));
    h = o_cfa(q, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, 0);
    if (h == INVALID_HANDLE_VALUE) return h;
    if (!WriteFile(h, a, na, &k, 0) || k != na || (nb && (!WriteFile(h, b, nb, &k, 0) || k != nb))) { CloseHandle(h); return INVALID_HANDLE_VALUE; }
    SetFilePointer(h, 0, 0, FILE_BEGIN); return h;
}

/* ---- 文章 ---- */
static int unesc(wchar_t *w)
{
    wchar_t *o = w, *p = w;
    for (; *p; p++) { if (*p == '\\' && p[1]) { p++; *o++ = *p == 'n' ? '\n' : *p == 'r' ? '\r' : *p == 't' ? '\t' : *p; } else *o++ = *p; }
    *o = 0; return (int)(o - w);
}
static HANDLE make_lan(const char *name)
{
    char q[MAX_PATH]; DWORD n; uint8_t *b, *o, *w; char *l, *nx, *t, *d; HANDLE h; static wchar_t W[8192];
    sprintf(q, "%s%s", g_dir, name); b = load_file(q, &n); if (!b) return INVALID_HANDLE_VALUE;
    o = w = (uint8_t *)malloc(n * 2 + 16); l = (char *)b; if (!memcmp(l, "\xef\xbb\xbf", 3)) l += 3;
    for (; l && *l; l = nx) {
        int k; nx = strchr(l, '\n'); if (nx) *nx++ = 0; k = (int)strlen(l); if (k && l[k - 1] == '\r') l[k - 1] = 0;
        t = strchr(l, '\t'); d = strchr(l, '.'); if (*l == '#' || !t || !d || d > t) continue;
        *t = 0; *d = ' '; k = (int)(t - l); memcpy(w, l, k); w += k; *w++ = ' ';
        if (!MultiByteToWideChar(CP_UTF8, 0, t + 1, -1, W, 8192)) W[0] = 0;
        k = unesc(W); memcpy(w, W, k * 2); w += k * 2; memcpy(w, "\0\n\0\r", 4); w += 4;
    }
    free(b);
    { int i; size_t u = w - o; const char *v; for (i = 0; (v = voice_text(i)) != 0; i++) {
        o = (uint8_t *)realloc(o, u + strlen(v) * 2 + 64); w = o + u; w += sprintf((char *)w, "tutvo %d ", i);
        if (MultiByteToWideChar(CP_UTF8, 0, v, -1, W, 8192)) { int k = unesc(W); memcpy(w, W, k * 2); w += k * 2; }
        memcpy(w, "\0\n\0\r", 4); w += 4; u = w - o;
    } }
    h = temp_file(o, (DWORD)(w - o), 0, 0); free(o); return h;
}

/* ---- フォント ---- */
#pragma pack(push, 1)
typedef struct { uint16_t ch; float v0, u0, v1, u1; int16_t off, adv; uint16_t w; } Rec;      /* ゲームの表と同じ並び（24 バイト） */
typedef struct { uint16_t ch, x, y; int16_t off, adv; uint16_t w; } Jp;
typedef struct { char id[4]; uint16_t w, h, n, ch; } FHead;                                 /* 続きに Jp[n]、w*h の 8bit 画像 */
#pragma pack(pop)
static uint8_t *font_bin(DWORD *n) { char q[MAX_PATH]; uint8_t *b; sprintf(q, "%sfont.bin", g_dir); b = load_file(q, n); if (b && memcmp(b, "BMJF", 4)) { free(b); b = 0; } return b; }
static uint8_t *orig(const char *path, const char *ext, DWORD *n) { char q[MAX_PATH]; size_t k = strlen(path); strcpy(q, path); strcpy(q + k - 3, ext); return load_file(q, n); }
static int tga_size(const uint8_t *t, int *w, int *h) { *w = t[12] | t[13] << 8; *h = t[14] | t[15] << 8; return t[2] == 2 && t[16] == 32; }
static HANDLE make_dat(const char *path)
{
    DWORD n, nt, nf; uint8_t *d = orig(path, "dat", &n), *t = orig(path, "tga", &nt), *f = font_bin(&nf), *o = 0; HANDLE r = INVALID_HANDLE_VALUE; int w, h, i, c;
    if (d && t && f && tga_size(t, &w, &h)) {
        FHead *H = (FHead *)f; Jp *j = (Jp *)(H + 1); Rec *R; c = *(uint16_t *)d;
        if (n >= 6u + c * 24 && w <= H->w && h <= H->h && *(uint16_t *)(d + 4) == H->ch) {
            o = (uint8_t *)malloc(6 + (c + H->n) * 24); memcpy(o, d, 6 + c * 24); *(uint16_t *)o = (uint16_t)(c + H->n); R = (Rec *)(o + 6);
            for (i = 0; i < c; i++, R++) { R->u0 *= (float)w / H->w; R->u1 *= (float)w / H->w; R->v0 *= (float)h / H->h; R->v1 *= (float)h / H->h; }
            for (i = 0; i < H->n; i++, R++, j++) {
                R->ch = j->ch; R->u0 = (float)j->x / H->w; R->u1 = (float)(j->x + j->w) / H->w; R->v0 = (float)j->y / H->h; R->v1 = (float)(j->y + H->ch) / H->h;
                R->off = j->off; R->adv = j->adv; R->w = j->w;
            }
            r = temp_file(o, 6 + (c + H->n) * 24, 0, 0); free(o);
        }
    }
    free(d); free(t); free(f); return r;
}
static HANDLE make_tex(const char *path)            /* A4R4G4B4 の DDS */
{
    DWORD nt, nf; uint8_t *t = orig(path, "tga", &nt), *f = font_bin(&nf); HANDLE r = INVALID_HANDLE_VALUE; int w, h, x, y;
    if (t && f && tga_size(t, &w, &h)) {
        FHead *H = (FHead *)f; uint8_t *a = f + sizeof *H + H->n * sizeof(Jp), *s = t + 18 + t[0]; int top = t[17] & 0x20, np = H->w * H->h; uint32_t D[32] = { 0 }; uint16_t *p;
        if (w <= H->w && h <= H->h && nf >= sizeof *H + H->n * sizeof(Jp) + np && (p = (uint16_t *)malloc(np * 2)) != 0) {
            for (x = 0; x < np; x++) p[x] = (uint16_t)(((a[x] + 8) / 17) * 0x1111);
            for (y = 0; y < h; y++) {
                const uint8_t *q = s + (top ? y : h - 1 - y) * w * 4;
                for (x = 0; x < w; x++, q += 4) p[y * H->w + x] = (uint16_t)((q[3] + 8) / 17 << 12 | (q[2] + 8) / 17 << 8 | (q[1] + 8) / 17 << 4 | (q[0] + 8) / 17);
            }
            D[0] = 0x20534444; D[1] = 124; D[2] = 0x100f; D[3] = H->h; D[4] = H->w; D[5] = H->w * 2; D[19] = 32; D[20] = 0x41; D[22] = 16; D[23] = 0xf00; D[24] = 0xf0; D[25] = 0xf; D[26] = 0xf000; D[27] = 0x1000;
            r = temp_file(D, 128, p, np * 2); free(p);
        }
    }
    free(t); free(f); return r;
}

HANDLE virt_file(const char *path)
{
    char l[MAX_PATH], *p; HANDLE h = INVALID_HANDLE_VALUE; size_t n = strlen(path), i;
    if (n >= MAX_PATH || n < 12) return h;
    for (i = 0; i <= n; i++) l[i] = path[i] == '/' ? '\\' : (char)tolower((unsigned char)path[i]);
    if ((p = strstr(l, "lockjp\\")) != 0) {
        if (!strcmp(p + 7, "english.lan")) return make_lan("text.tsv");
        if (!_stricmp(l + n - 5, ".lanx")) return temp_file("\xff\xfe", 2, 0, 0);     /* 大文字と小文字の対応表。英語版は空 */
        return h;
    }
    if ((p = strstr(l, "fonts\\batang2_24.")) != 0) { if (!strcmp(p + 17, "dat")) return make_dat(path); if (!strcmp(p + 17, "tga")) return make_tex(path); }
    return h;
}
