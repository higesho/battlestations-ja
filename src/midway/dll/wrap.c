/* 折り返し: ゲームは空白でしか折らない。文字を渡す関数の入口で、日本語の行の切れ目に改行を入れて渡す */
#include "bmjp.h"
#include <string.h>
#include "minhook/include/MinHook.h"

typedef struct { int n; const wchar_t *p; } Str;
typedef void(__fastcall *SetText_t)(uint8_t *self, void *edx, Str *s);
typedef uint8_t *(__fastcall *Glyph_t)(void *font, void *edx, int ch);
static SetText_t o_settext;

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
static float adv(void *font, wchar_t c) { uint8_t *g = ((Glyph_t)g_addr[S_GLYPH])(font, 0, c); return g ? (float)*(uint16_t *)(g + 0x12) : 0; }
static int wrap(void *font, const wchar_t *s, float W, wchar_t *o, int *lines)
{
    int i = 0, k = 0; *lines = 1;
    while (s[i]) {
        float x = 0; int st = i, b = -1, good = -1, kb = -1, st2 = -1, j; float gx = 0, sx = 0;
        for (j = i; s[j] && s[j] != '\n'; j++) {
            float w = adv(font, s[j]);
            if (x + w > W && j > st && s[j] != ' ') break;
            x += w;
            if (s[j + 1] && s[j + 1] != '\n') {
                if (can_break(s[j], s[j + 1])) { b = j + 1; if (s[j] == ' ' || in_set(s[j], L"、。！？」』…") || (hira(s[j]) && !hira(s[j + 1]))) { good = b; gx = x; }
                    if (s[j] == ' ' || in_set(s[j], L"、。！？」』…") || (in_set(s[j], L"をにはがでとへも") && !hira(s[j + 1]))) { st2 = b; sx = x; } }   /* 句読点と助詞の後ろを優先 */
                if (!in_set(s[j + 1], NOHEAD)) kb = j + 1;
            }
        }
        if (s[j] && s[j] != '\n') {      /* 入り切らない。文節らしい切れ目が行の 6 割より後ろにあればそこで折る */
            int e = st2 > st && sx > W * 0.6f ? st2 : good > st && gx > W * 0.6f ? good : b > st ? b : kb > st ? kb : j, m, rest = 0;
            for (m = e; s[m] && s[m] != '\n' && rest < 3; m++) rest++;
            if (rest < 3 && good > st && good < e && gx > W * 0.5f) e = good;      /* 最後の行が 1〜2 字だけにならないように */
            for (; i < e; i++) if (k < MAXC) o[k++] = s[i];
            while (k && o[k - 1] == ' ') k--;
            while (s[i] == ' ') i++;
            if (k < MAXC) o[k++] = '\n'; (*lines)++;
        } else {
            for (; i < j; i++) if (k < MAXC) o[k++] = s[i];
            if (s[i] == '\n') { if (k < MAXC) o[k++] = '\n'; i++; (*lines)++; }
        }
    }
    o[k] = 0; return k;
}
/* 文字を置く部品に文字列を渡す入口。ここで改行を入れておけば、頂点の置き場も改行の分まで確保される
 *（並べる関数の側で足すと、ゲームは改行も 1 字と数えるので置き場からあふれる） */
static void __fastcall h_settext(uint8_t *self, void *edx, Str *s)
{
    static wchar_t o[MAXC + 8]; const wchar_t *p = s ? s->p : 0, *q; Str t; void *font = *(void **)(self + 0x98); float W = (float)(int)(*(float *)(self + 0x20) * 960.0f); int lines = 1, jp = 0;
    if (p && s->n && font) {
        if ((q = name_find(p)) != 0) p = q;
        for (q = p; *q; q++) if (is_jp(*q)) { jp = 1; break; }
        if (jp && self[0x8c] && W > 0 && wcslen(p) < MAXC - 200) { t.n = wrap(font, p, W, o, &lines); t.p = o; }
        else { t.n = (int)wcslen(p); t.p = p; }
#ifdef BMJP_TEST
        test_text(s->p, t.p, self[0x8c] ? (int)W : -(int)W, lines, (float *)self);
#endif
        if (p != s->p || jp) s = &t;
    }
    o_settext(self, edx, s);
}
int wrap_init(void)
{
    name_load();
    return MH_CreateHook((void *)g_addr[S_SETTEXT], h_settext, (void **)&o_settext) == MH_OK && MH_EnableHook((void *)g_addr[S_SETTEXT]) == MH_OK;
}
