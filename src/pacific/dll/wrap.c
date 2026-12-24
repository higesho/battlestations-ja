/* 折り返し: ゲームは空白でしか折らない。文字を並べる関数の入口で、日本語の行の切れ目に改行を入れて渡す */
#include "bpjp.h"
#include <string.h>
#include "minhook/include/MinHook.h"

typedef struct { int n; const wchar_t *p; } Str;
typedef void(__fastcall *Layout_t)(uint8_t *self, void *edx, Str *s);
typedef uint8_t *(__fastcall *Glyph_t)(void *font, void *edx, int ch);
static Layout_t o_layout;

#define NOHEAD L"、。，．・：；？！゛゜ヽヾゝゞ々ー’”）〕］｝〉》」』】ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ…‥～％%,.!?:;)'\""
#define NOTAIL L"‘“（〔［｛〈《「『【("
static int is_jp(wchar_t c) { return (c >= 0x3000 && c <= 0x9fff) || (c >= 0xff00 && c <= 0xffef) || c == 0x2026 || c == 0x2015; }
static int in_set(wchar_t c, const wchar_t *t) { return c && wcschr(t, c) != 0; }
static int kata(wchar_t c) { return (c >= 0x30a1 && c <= 0x30fa) || c == L'ー'; }
static int hira(wchar_t c) { return c >= 0x3041 && c <= 0x3096; }
static int can_break(wchar_t a, wchar_t b)     /* a と次の b の間で折れるか */
{
    if (a == L' ' || !b || b == L' ' || b == L'\n') return 1;
    if (!is_jp(a) && !is_jp(b)) return 0;
    if (in_set(b, NOHEAD) || in_set(a, NOTAIL)) return 0;
    if (kata(a) && kata(b)) return 0;
    return 1;
}
#define MAXC 2000
static float g_sc;
static float adv(void *font, wchar_t c) { uint8_t *g = ((Glyph_t)g_addr[S_GLYPH])(font, 0, c); return g ? (float)*(uint16_t *)(g + 0x12) * g_sc : 0; }
/* a と b の間で折ったときの見苦しさ（小さいほどよい） */
static float ugly(wchar_t z, wchar_t a, wchar_t b)
{
    int ka = is_jp(a) && !hira(a) && !kata(a), kb = is_jp(b) && !hira(b) && !kata(b);
    if (in_set(a, L"。！？…")) return 0;
    if (a == L' ' || b == L' ' || in_set(a, L"、」』）・") || in_set(b, L"「『（")) return 1;
    if (hira(a) && !hira(b)) return (a == L'お' || a == L'ご') && !hira(z) ? 8.0f : 2.0f;
    if (a == L'を' || (in_set(a, L"はがでにとも") && !hira(z))) return hira(b) ? 10.0f : 3.0f;
    if (hira(b)) return hira(a) ? 10.0f : 22.0f;
    if (ka && kb) return 18;
    if (!is_jp(a) && is_jp(b)) return 7;
    return a == L'：' ? 6.0f : 4.0f;
}
/* 1 段落を折る。行数を最も少なくし、その中で切れ目が自然で行の長さがそろうものを選ぶ。5 行以上の長文だけは行が増えるのも許す */
static int para(const wchar_t *s, const float *x, int n, float W, wchar_t *o, int k, int *lines)
{
    static float cost[MAXC + 1]; static int from[MAXC + 1]; static short brk[MAXC + 1]; int i, j, m, big;
    float per; big = x[n] > W * 5; per = big ? 12.0f : 1000.0f;
    cost[0] = 0; from[0] = -1;
    for (j = 1; j <= n; j++) {
        int ok = j == n || can_break(s[j - 1], s[j]); float u; cost[j] = 1e30f; from[j] = -1;
        if (j < n && s[j] == ' ') continue;                 /* 空白は行末に付ける */
        if (!ok && j < n && in_set(s[j], NOHEAD)) continue;
        u = j == n ? 0 : ok ? ugly(j > 1 ? s[j - 2] : 0, s[j - 1], s[j]) : 1500.0f;
        for (i = j - 1; i >= 0; i--) {
            int e = j; float w, r, c; while (e > i + 1 && s[e - 1] == ' ') e--;
            w = x[e] - x[i]; if (w > W && i < j - 1) { if (x[j] - x[i] > W + 200) break; continue; }
            if (cost[i] >= 1e30f) continue;
            r = (W - w) / W; if (r < 0) r = 0;
            c = cost[i] + per + u + (j == n ? (i && j - i < 3 ? 12.0f : 3.0f * r * r) : 20.0f * r * r);
            if (c < cost[j]) { cost[j] = c; from[j] = i; }
        }
    }
    if (from[n] < 0) { for (i = 0; i < n && k < MAXC; i++) o[k++] = s[i]; return k; }
    for (m = 0, j = n; j > 0; j = from[j]) brk[m++] = (short)j;
    for (i = 0; m-- > 0; i = brk[m]) {
        for (j = i; j < brk[m] && k < MAXC; j++) o[k++] = s[j];
        if (m) { while (k && o[k - 1] == ' ') k--; if (k < MAXC) o[k++] = '\n'; (*lines)++; }
    }
    return k;
}
static int wrap(void *font, const wchar_t *s, float W, wchar_t *o, int *lines)
{
    static float x[MAXC + 1]; int i = 0, k = 0, n; *lines = 1;
    for (;;) {
        x[0] = 0; for (n = 0; s[i + n] && s[i + n] != '\n'; n++) x[n + 1] = x[n] + adv(font, s[i + n]);
        if (n && x[n] > W) k = para(s + i, x, n, W, o, k, lines); else { int j; for (j = 0; j < n && k < MAXC; j++) o[k++] = s[i + j]; }
        i += n; if (!s[i]) break;
        if (k < MAXC) o[k++] = '\n'; i++; (*lines)++;
    }
    o[k] = 0; return k;
}
/* 文字の部品: +20 幅（画面幅を 1 とする）, +fc 折り返すか, +108 フォント, +1d8 倍率 */
static void __fastcall h_layout(uint8_t *self, void *edx, Str *s)
{
    static wchar_t o[MAXC + 8]; const wchar_t *p = s ? s->p : 0, *q; Str t; void *font = *(void **)(self + 0x108); float W = *(float *)(self + 0x20) * 960.0f; int lines = 1, jp = 0;
    if (p && font) {
        if ((q = name_find(p)) != 0 || (q = date_fix(p)) != 0) p = q;
        for (q = p; *q; q++) if (is_jp(*q)) { jp = 1; break; }
        g_sc = *(float *)(self + 0x1d8);
        if (jp && self[0xfc] && W > 8 && wcslen(p) < MAXC - 200) { t.n = wrap(font, p, W, o, &lines); t.p = o; }
        else { t.n = (int)wcslen(p); t.p = p; }
#ifdef BPJP_TEST
        test_text(s->p, t.p, (int)W, lines, (float *)self);
#endif
        s = &t;
    }
    o_layout(self, edx, s);
}
int wrap_init(void)
{
    name_load();
    return MH_CreateHook((void *)g_addr[S_SETTEXT], h_layout, (void **)&o_layout) == MH_OK && MH_EnableHook((void *)g_addr[S_SETTEXT]) == MH_OK;
}
