/* 代わりに読ませるファイルを作る。どれも一時ファイルで、ゲームが閉じると消える
 *  bsp.mpkg  ゲームの修正パック（暗号化した zip）。元の中身に次のものを足す
 *    lockit/english.lan   ← text.tsv（鍵 TAB 訳）
 *    fonts/fonts.lua, arial18.dat, viper19.dat, jpfont.tga ← ゲームの字形（Skel_Init.mpak）に font.bin の日本語の字形を足す
 *  *.mws     ムービーの字幕の時刻表 ← movies.tsv */
#include "bpjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define JPTEX "jpfont.tga"
#define BLK 753
#define KLEN 537

int data_ok(void)
{
    char q[MAX_PATH]; static const char *f[] = { "text.tsv", "font.bin" }; int i;
    for (i = 0; i < 2; i++) { sprintf(q, "%s%s", g_dir, f[i]); if (GetFileAttributesA(q) == INVALID_FILE_ATTRIBUTES) return 0; }
    return 1;
}
static HANDLE temp_file(const void *a, DWORD na)
{
    char d[MAX_PATH], q[MAX_PATH + 40]; HANDLE h; DWORD k; static LONG no;
    GetTempPathA(MAX_PATH, d); sprintf(q, "%sbpjp_%lu_%ld.tmp", d, GetCurrentProcessId(), InterlockedIncrement(&no));
    h = o_cfa(q, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, 0);
    if (h == INVALID_HANDLE_VALUE) return h;
    if (!WriteFile(h, a, na, &k, 0) || k != na) { CloseHandle(h); return INVALID_HANDLE_VALUE; }
    SetFilePointer(h, 0, 0, FILE_BEGIN); return h;
}

/* ---- zip を足していく ---- */
typedef struct { uint8_t *p; uint32_t n, cap; } Buf;
static void add(Buf *b, const void *p, uint32_t n)
{
    if (b->n + n > b->cap) { b->cap = (b->n + n) * 5 / 4 + 65536; b->p = (uint8_t *)realloc(b->p, b->cap); if (!b->p) { b->n = b->cap = 0; return; } }
    memcpy(b->p + b->n, p, n); b->n += n;
}
static void w16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void w32(uint8_t *p, uint32_t v) { w16(p, v); w16(p + 2, v >> 16); }
static uint32_t r16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t r32(const uint8_t *p) { return r16(p) | r16(p + 2) << 16; }
static uint32_t crc(const uint8_t *p, uint32_t n)
{
    static uint32_t t[256]; uint32_t c, i; int k;
    if (!t[1]) for (i = 0; i < 256; i++) { c = i; for (k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ c >> 1 : c >> 1; t[i] = c; }
    for (c = ~0u; n--; p++) c = t[(c ^ *p) & 255] ^ c >> 8;
    return ~c;
}
static void put(Buf *z, Buf *cd, int *cnt, const char *name, const uint8_t *d, uint32_t n)      /* ゲームは必ず展開するので、無圧縮のブロックに分けた deflate にして入れる */
{
    uint8_t h[46]; uint32_t c = crc(d, n), at = z->n, k = (uint32_t)strlen(name), cs = n + 5 * (n / 65535 + 1), i = 0;
    memset(h, 0, sizeof h); w32(h, 0x04034b50); w16(h + 4, 20); w16(h + 8, 8); w16(h + 12, 0x3aa6); w32(h + 14, c); w32(h + 18, cs); w32(h + 22, n); w16(h + 26, k);
    add(z, h, 30); add(z, name, k);
    for (;;) { uint32_t m = n - i > 65535 ? 65535 : n - i; uint8_t q[5]; q[0] = m < 65535; w16(q + 1, m); w16(q + 3, ~m); add(z, q, 5); add(z, d + i, m); i += m; if (q[0]) break; }
    memset(h, 0, sizeof h); w32(h, 0x02014b50); w16(h + 4, 20); w16(h + 6, 20); w16(h + 10, 8); w16(h + 14, 0x3aa6); w32(h + 16, c); w32(h + 20, cs); w32(h + 24, n); w16(h + 28, k); w32(h + 42, at);
    add(cd, h, 46); add(cd, name, k); ++*cnt;
}
static void crypt(uint8_t *out, const uint8_t *in, uint32_t n, const uint8_t *key, int enc)
{
    uint32_t i, last = n / BLK;
    for (i = 0; i < n; i++) { uint32_t b = i / BLK, l = b == last ? n - last * BLK : BLK, p = b * BLK + l - 1 - i % l; if (enc) out[p] = in[i] ^ key[p % KLEN]; else out[i] = in[p] ^ key[p % KLEN]; }
}

/* ---- 文章 ---- */
static int unesc(wchar_t *w)
{
    wchar_t *o = w, *p = w;
    for (; *p; p++) { if (*p == '\\' && p[1] == 'n') { p++; *o++ = '\n'; } else *o++ = *p; }
    *o = 0; return (int)(o - w);
}
static int make_lan(Buf *o)
{
    char q[MAX_PATH]; DWORD n; uint8_t *b; char *l, *nx, *t; static wchar_t W[8192]; char *d;
    sprintf(q, "%stext.tsv", g_dir); b = load_file(q, &n); if (!b) return 0;
    l = (char *)b; if (!memcmp(l, "\xef\xbb\xbf", 3)) l += 3;
    for (; l && *l; l = nx) {
        int k; nx = strchr(l, '\n'); if (nx) *nx++ = 0; k = (int)strlen(l); if (k && l[k - 1] == '\r') l[k - 1] = 0;
        t = strchr(l, '\t'); d = strchr(l, '.'); if (*l == '#' || !t || !d || d > t) continue;
        *t = 0; *d = ' '; if (!MultiByteToWideChar(CP_UTF8, 0, t + 1, -1, W, 8192)) W[0] = 0;
        k = unesc(W); add(o, l, (uint32_t)(t - l)); add(o, " ", 1); add(o, W, k * 2); add(o, "\0\n\0\r", 4);
    }
    free(b); return o->n > 0;
}

/* ---- ゲームの字形を取り出す ---- */
static uint8_t *from_mpak(const char *pak, const char *name, DWORD *n)
{
    char q[MAX_PATH]; HANDLE h; uint8_t H[16], *toc = 0, *r = 0; DWORD k; uint32_t a, b, i, cnt; const uint8_t *p, *e;
    sprintf(q, "%s%s", g_root, pak); h = o_cfa(q, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return 0;
    if (ReadFile(h, H, 16, &k, 0) && k == 16 && !memcmp(H, "MPAK", 4) && (a = r32(H + 4)) < 4000000 && (toc = (uint8_t *)malloc(a + 16)) != 0 && ReadFile(h, toc, a, &k, 0) && k == a) {
        b = r32(H + 8); cnt = r16(H + 12); p = toc + 4; e = toc + a;
        for (i = 0; i < cnt && p + 16 < e; i++) {
            uint32_t cs = r32(p + 2), us = r32(p + 6), nl = p[11]; const uint8_t *z = p + 13 + nl;
            if (z + 6 > e) break;
            if (nl == strlen(name) && !_strnicmp((const char *)p + 12, name, nl) && us < 8000000 && cs < 8000000) {
                uint8_t *c = (uint8_t *)malloc(cs + 4); r = (uint8_t *)malloc(us + 4); SetFilePointer(h, 16 + a + b + r32(z + 2), 0, FILE_BEGIN);
                if (!c || !r || !ReadFile(h, c + 2, cs, &k, 0) || k != cs || (p[10] ? (c[0] = 0x78, c[1] = 0x9c, zinflate(c, cs + 2, r, us)) != (long)us : (memcpy(r, c + 2, us), 0))) { free(r); r = 0; }
                free(c); *n = us; break;
            }
            p = z + 2 + 4 * r16(z);
        }
    }
    free(toc); CloseHandle(h); return r;
}
#pragma pack(push, 1)
typedef struct { uint16_t ch; float v0, u0, v1, u1; int16_t off, adv; uint16_t w; } Rec;      /* ゲームの表と同じ並び（24 バイト） */
typedef struct { uint16_t ch, x, y, w, h; int16_t off, adv, gw; } Jp;                        /* 画像の場所（倍の細かさ）と、ゲームの単位の幅 */
typedef struct { char id[4]; uint16_t w, h, n, ch; } FHead;                                 /* 続きに Jp[n]、w*h の 8bit 画像 */
#pragma pack(pop)
#define GAMEFONTS "mpak\\global\\Skel_Init.mpak"
static int make_dat(Buf *o, const char *name, const FHead *H, int ox)
{
    DWORD n; uint8_t *d = from_mpak(GAMEFONTS, name, &n); const Jp *j = (const Jp *)(H + 1); Rec r; int i, c, k; uint8_t hd[6]; static uint8_t have[8192];
    if (!d || n < 6 || (c = r16(d)) * 24 + 6 > (int)n || r16(d + 4) != H->ch) { free(d); return 0; }
    memset(have, 0, sizeof have); for (i = 0; i < c; i++) { k = r16(d + 6 + i * 24); have[k >> 3] |= 1 << (k & 7); }
    memcpy(hd, d, 6); for (i = k = 0; i < H->n; i++) if (!(have[j[i].ch >> 3] >> (j[i].ch & 7) & 1)) k++;
    w16(hd, c + k); add(o, hd, 6);
    for (i = 0; i < c; i++) { memcpy(&r, d + 6 + i * 24, 24); r.u0 = (r.u0 * 512 + ox) / H->w; r.u1 = (r.u1 * 512 + ox) / H->w; r.v0 = r.v0 * 256 / H->h; r.v1 = r.v1 * 256 / H->h; add(o, &r, 24); }
    for (i = 0; i < H->n; i++, j++) {
        if (have[j->ch >> 3] >> (j->ch & 7) & 1) continue;
        r.ch = j->ch; r.u0 = (float)j->x / H->w; r.u1 = (float)(j->x + j->w) / H->w; r.v0 = (float)j->y / H->h; r.v1 = (float)(j->y + j->h) / H->h; r.off = j->off; r.adv = j->adv; r.w = j->gw; add(o, &r, 24);
    }
    free(d); return 1;
}
static int blit(uint16_t *p, const FHead *H, const char *name, int ox)
{
    DWORD n; uint8_t *t = from_mpak(GAMEFONTS, name, &n); int x, y, top; const uint8_t *q;
    if (!t || n < 18 + 512 * 256 * 4 || t[2] != 2 || t[16] != 32 || r16(t + 12) != 512 || r16(t + 14) != 256) { free(t); return 0; }
    top = t[17] & 0x20;
    for (y = 0; y < 256; y++) for (x = 0, q = t + 18 + t[0] + (top ? y : 255 - y) * 2048; x < 512; x++, q += 4)
        p[y * H->w + ox + x] = (uint16_t)((q[3] + 8) / 17 << 12 | (q[2] + 8) / 17 << 8 | (q[1] + 8) / 17 << 4 | (q[0] + 8) / 17);
    free(t); return 1;
}
static int make_tex(Buf *o, const FHead *H)         /* A4R4G4B4 の DDS */
{
    const uint8_t *a = (const uint8_t *)(H + 1) + H->n * sizeof(Jp); int i, np = H->w * H->h; uint32_t D[32] = { 0 }; uint16_t *p = (uint16_t *)malloc(np * 2); int ok;
    if (!p) return 0;
    for (i = 0; i < np; i++) p[i] = (uint16_t)(((a[i] + 8) / 17) << 12 | 0xfff);
    ok = blit(p, H, "fonts/arial18.tga", 0) && blit(p, H, "fonts/viper19.tga", 512);
    D[0] = 0x20534444; D[1] = 124; D[2] = 0x100f; D[3] = H->h; D[4] = H->w; D[5] = H->w * 2; D[19] = 32; D[20] = 0x41; D[22] = 16; D[23] = 0xf00; D[24] = 0xf0; D[25] = 0xf; D[26] = 0xf000; D[27] = 0x1000;
    add(o, D, 128); add(o, p, np * 2); free(p); return ok;
}
static const char FONTS_LUA[] =
"Fonts = {\n"
"[\"Arial20\"]={[\"scale_ratio\"]=1.2,[\"datafiles\"]={{[\"Data\"]=\"arial18.dat\",[\"GFX\"]=\"" JPTEX "\"}}},\n"
"[\"Arial18\"]={[\"scale_ratio\"]=1,[\"datafiles\"]={{[\"Data\"]=\"arial18.dat\",[\"GFX\"]=\"" JPTEX "\"}}},\n"
"[\"Arial16\"]={[\"scale_ratio\"]=8/9,[\"datafiles\"]={{[\"Data\"]=\"arial18.dat\",[\"GFX\"]=\"" JPTEX "\"}}},\n"
"[\"Arial15\"]={[\"scale_ratio\"]=5/6,[\"datafiles\"]={{[\"Data\"]=\"arial18.dat\",[\"GFX\"]=\"" JPTEX "\"}}},\n"
"[\"Viper19\"]={[\"scale_ratio\"]=1,[\"uppercase_only\"]=true,[\"datafiles\"]={{[\"Data\"]=\"viper19.dat\",[\"GFX\"]=\"" JPTEX "\"}}},\n"
"}\n";

#define FAIL do { glog("pack: %d 行で中止", __LINE__); goto out; } while (0)
static uint8_t *g_pack; static DWORD g_npack;
static const char *OURS[] = { "lockit/english.lan", "lockit/englishauthentic.lan", "fonts/fonts.lua", "fonts/arial18.dat", "fonts/viper19.dat", "fonts/" JPTEX };
#ifdef BPJP_TEST     /* 試験: BSPacific_JP/overlay.txt の各行のファイルを重ねる */
static char g_ov[20][120]; static int g_nov;
static int test_hidden(const char *n, uint32_t l) { int i; for (i = 0; i < g_nov; i++) if (strlen(g_ov[i]) == l && !_strnicmp(g_ov[i], n, l)) return 1; return 0; }
static void test_list(void) { char q[MAX_PATH]; DWORD n; char *b, *t; sprintf(q, "%soverlay.txt", g_dir); b = (char *)load_file(q, &n); g_nov = 0; if (b) for (t = strtok(b, "\r\n"); t && g_nov < 20; t = strtok(0, "\r\n")) strcpy(g_ov[g_nov++], t); free(b); }
static void test_overlay(void (*pf)(Buf *, Buf *, int *, const char *, const uint8_t *, uint32_t), Buf *z, Buf *cd, int *cnt) { int i; char q[MAX_PATH], *c; DWORD n; for (i = 0; i < g_nov; i++) { uint8_t *b; sprintf(q, "%sov\\%s", g_dir, g_ov[i]); for (c = q; *c; c++) if (*c == '/') *c = '\\'; b = load_file(q, &n); glog("overlay %s %u", g_ov[i], b ? n : 0); if (b) pf(z, cd, cnt, g_ov[i], b, n); free(b); } }
#else
#define test_hidden(a, b) 0
#endif
static int build(const char *path, const uint8_t *key)
{
    DWORD n, nf; uint8_t *e = load_file(path, &n), *d = 0, *f = 0; char q[MAX_PATH]; Buf z = { 0 }, cd = { 0 }, t = { 0 }; int cnt = 0, ok = 0, i; uint32_t p, end, at; FHead *H;
    sprintf(q, "%sfont.bin", g_dir); f = load_file(q, &nf); H = (FHead *)f;
    if (!e || !f || n < 100 || nf < sizeof *H || memcmp(H->id, "BPJF", 4) || nf < sizeof *H + H->n * sizeof(Jp) + H->w * H->h || !(d = (uint8_t *)malloc(n))) FAIL;
#ifdef BPJP_TEST
    test_list();
#endif
    crypt(d, e, n, key, 0); if (r32(d) != 0x04034b50) FAIL;
    for (end = n - 22; end > n - 2000 && r32(d + end) != 0x06054b50; end--); if (r32(d + end) != 0x06054b50) FAIL;
    at = r32(d + end + 16); if (at >= end) FAIL;
    for (p = 0; p + 30 < n && r32(d + p) == 0x04034b50; p += 30 + r16(d + p + 26) + r16(d + p + 28) + r32(d + p + 18)); /* 目次の始まり（元の終端記録は 1 バイトもずれていないとは限らないので実際に歩く） */
    if (r32(d + p) != 0x02014b50) FAIL;
    add(&z, d, p);
    for (; p + 46 < n && r32(d + p) == 0x02014b50;) {
        uint32_t nl = r16(d + p + 28), len = 46 + nl + r16(d + p + 30) + r16(d + p + 32);
        for (i = 0; i < 6; i++) if (nl == strlen(OURS[i]) && !_strnicmp((char *)d + p + 46, OURS[i], nl)) break;
        if (i == 6 && !test_hidden((char *)d + p + 46, nl)) { add(&cd, d + p, len); cnt++; }
        p += len;
    }
    if (!make_lan(&t)) FAIL; put(&z, &cd, &cnt, OURS[0], t.p, t.n); put(&z, &cd, &cnt, OURS[1], t.p, t.n); t.n = 0;
    put(&z, &cd, &cnt, OURS[2], (const uint8_t *)FONTS_LUA, sizeof FONTS_LUA - 1);
    if (!make_dat(&t, OURS[3], H, 0)) FAIL; put(&z, &cd, &cnt, OURS[3], t.p, t.n); t.n = 0;
    if (!make_dat(&t, OURS[4], H, 512)) FAIL; put(&z, &cd, &cnt, OURS[4], t.p, t.n); t.n = 0;
    if (!make_tex(&t, H)) FAIL; put(&z, &cd, &cnt, OURS[5], t.p, t.n);
#ifdef BPJP_TEST
    test_overlay(put, &z, &cd, &cnt);
#endif
    { uint8_t E[22] = { 0 }; at = z.n; w32(E, 0x06054b50); w16(E + 8, cnt); w16(E + 10, cnt); w32(E + 12, cd.n); w32(E + 16, at); add(&z, cd.p, cd.n); add(&z, E, 22); }
    if (z.p && (g_pack = (uint8_t *)malloc(z.n)) != 0) { crypt(g_pack, z.p, z.n, key, 1); g_npack = z.n; ok = 1; }
out:
    free(e); free(d); free(f); free(z.p); free(cd.p); free(t.p); glog("pack %d %u", ok, g_npack); return ok;
}
HANDLE make_pack(const char *path, const uint8_t *key)
{
    static CRITICAL_SECTION cs; static LONG init; static int st; HANDLE h = INVALID_HANDLE_VALUE; static char tmp[MAX_PATH + 40];
    if (!InterlockedExchange(&init, 1)) InitializeCriticalSection(&cs);
    EnterCriticalSection(&cs);
    if (!st) st = build(path, key) ? 1 : 2;
    if (st == 1) h = temp_file(g_pack, g_npack);
    LeaveCriticalSection(&cs); (void)tmp; return h;
}
HANDLE movie_sub(const char *path)
{
    /* movies.tsv: ムービー名 TAB 鍵 TAB 始まり秒 TAB 終わり秒 */
    char q[MAX_PATH], nm[64], l[400], *b, *s, *nx; const char *p = path, *a; DWORD n; Buf o = { 0 }; HANDLE h = INVALID_HANDLE_VALUE; int c = 0;
    for (a = path; *a; a++) if (*a == '\\' || *a == '/') p = a + 1;
    if (strlen(p) > 60) return h; strcpy(nm, p); nm[strlen(nm) - 4] = 0;
    sprintf(q, "%smovies.tsv", g_dir); b = (char *)load_file(q, &n); if (!b) return h;
    add(&o, "subtitles = {\n", 14);
    for (s = b; s && *s; s = nx) {
        char mv[64], k[96]; float t0, t1; nx = strchr(s, '\n'); if (nx) *nx++ = 0;
        if (*s == '#' || sscanf(s, "%63[^\t]\t%95[^\t]\t%f\t%f", mv, k, &t0, &t1) != 4 || _stricmp(mv, nm)) continue;
        sprintf(l, "\t{\"%s\", %.2f, %.2f, false, true},\n", k, t0, t1); add(&o, l, (uint32_t)strlen(l)); c++;
    }
    add(&o, "}\n", 2); if (c) h = temp_file(o.p, o.n); free(o.p); free(b); return h;
}
