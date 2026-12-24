/* 訳表に鍵のない、ミッションの中に直書きされた名前など（names.tsv: 英文 TAB 訳）。表示する時に置き換える */
#include "bmjp.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdlib.h>
typedef struct { wchar_t *e, *j; } Nm;
static Nm *g_nm; static int g_n;
static int cmp(const void *a, const void *b) { return wcscmp(((const Nm *)a)->e, ((const Nm *)b)->e); }
int name_load(void)
{
    char q[MAX_PATH]; DWORD n; uint8_t *b; wchar_t *w, *l, *nx, *t; int c = 0, k;
    sprintf(q, "%snames.tsv", g_dir); b = load_file(q, &n); if (!b) return 0;
    w = (wchar_t *)malloc((n + 2) * 2); k = MultiByteToWideChar(CP_UTF8, 0, (char *)b, n, w, n + 1); w[k] = 0; free(b);
    for (l = w; *l; l++) if (*l == '\n') c++;
    g_nm = (Nm *)malloc((c + 2) * sizeof(Nm)); l = w; if (*l == 0xfeff) l++;
    for (; l && *l; l = nx) {
        nx = wcschr(l, '\n'); if (nx) { if (nx > l && nx[-1] == '\r') nx[-1] = 0; *nx++ = 0; }
        if (*l == '#' || !(t = wcschr(l, '\t'))) continue;
        *t = 0; g_nm[g_n].e = l; g_nm[g_n++].j = t + 1;
    }
    qsort(g_nm, g_n, sizeof(Nm), cmp); return g_n;
}
static int dig(wchar_t c) { return c >= '0' && c <= '9'; }
/* 「Cutter No. 12」「Hangar 3」「Heavy AA 2_2」: 番号を除いた名前で引き、番号を付け直す（_2 のような通し番号は捨てる） */
static const wchar_t *numbered(const wchar_t *s)
{
    static wchar_t R[64]; wchar_t b[48], num[12]; int n = (int)wcslen(s), i, no = 0; Nm k, *r;
    if (n < 3 || n > 47 || s[0] >= 0x80) return 0;
    wcscpy(b, s);
    while (n > 2 && b[n - 1] == ' ') b[--n] = 0;
    for (;;) { i = n; while (i > 1 && dig(b[i - 1])) i--; if (i < n && b[i - 1] == '_') b[n = i - 1] = 0; else break; }
    for (i = n; i > 1 && dig(b[i - 1]); i--) ;
    if (n - i > 9) return 0;
    wcscpy(num, b + i); b[n = i] = 0;
    while (n > 1 && b[n - 1] == ' ') b[--n] = 0;
    if (*num && n > 4 && b[n - 1] == '.') b[--n] = 0;
    if (*num && n > 3 && b[n - 1] == 'o' && b[n - 2] == 'N' && b[n - 3] == ' ') { b[n -= 3] = 0; no = 1; }
    k.e = b; r = (Nm *)bsearch(&k, g_nm, g_n, sizeof(Nm), cmp); if (!r || wcslen(r->j) > 40) return 0;
    if (!*num) return r->j;
    swprintf(R, 64, no ? L"%s %s\x53f7" : L"%s %s", r->j, num); return R;
}
/* 飛行隊の札はゲームがその場でつなぐ: 「5xKi-43 Oscar-III」= 機数 x 機種名 - 隊の番号（ローマ数字）。機種名だけ引いて「隼-III×5」にする */
static const wchar_t *squad(const wchar_t *s)
{
    static wchar_t R[80]; wchar_t b[48], rom[8] = L""; const wchar_t *j; int n, i, c = 0, jp = 0; Nm k, *r;
    if (dig(s[0]) && s[1] == 'x' && s[2] > ' ') { c = s[0] - '0'; s += 2; }
    else if (dig(s[0]) && dig(s[1]) && s[2] == 'x' && s[3] > ' ') { c = (s[0] - '0') * 10 + s[1] - '0'; s += 3; }
    n = (int)wcslen(s); if (n < 2 || n > 47) return 0;
    wcscpy(b, s);
    for (i = n; i > 1 && (b[i - 1] == 'I' || b[i - 1] == 'V' || b[i - 1] == 'X'); i--) ;
    if (i < n && n - i < 7 && i > 2 && b[i - 1] == '-') { wcscpy(rom, b + i - 1); b[i - 1] = 0; }
    if (!c && !*rom) return 0;
    for (i = 0; b[i]; i++) if (b[i] >= 0x3000) jp = 1;
    if (jp) j = b;
    else { k.e = b; r = (Nm *)bsearch(&k, g_nm, g_n, sizeof(Nm), cmp); j = r ? r->j : numbered(b); if (!j) return 0; }
    for (i = n = 0; j[i]; i++) n += j[i] < 0x100 ? 7 : 11;                  /* 名札の枠（およそ 130）を超えるなら「F4F 」などの型式を省く */
    if (n + (int)wcslen(rom) * 7 + (c ? 18 : 0) > 130 && j[0] < 0x100) { const wchar_t *sp = wcschr(j, ' '); if (sp && sp[1] >= 0x3000) j = sp + 1; }
    if (c) swprintf(R, 80, L"%s%s\xd7%d", j, rom, c); else swprintf(R, 80, L"%s%s", j, rom);
    return R;
}
static const wchar_t *name_find1(const wchar_t *s)
{
    Nm k, *r; static wchar_t D[40]; int m, d, y, e = 0;
    if (*s >= '1' && *s <= '9' && (s[1] == 0x6708 || (s[1] && s[2] == 0x6708)) && swscanf(s, L"%d\x6708 %d, %d%n", &m, &d, &y, &e) == 3 && y > 1900 && (!s[e] || (s[e] == '.' && !s[e + 1]))) {
        swprintf(D, 40, L"%d\x5e74%d\x6708%d\x65e5", y, m, d); return D;      /* ゲームは「月 日, 年.」の順でつなぐ */
    }
    if (!g_n || !*s) return 0;
    k.e = (wchar_t *)s; r = (Nm *)bsearch(&k, g_nm, g_n, sizeof(Nm), cmp); if (r) return r->j;
    if (wcslen(s) < 56) { const wchar_t *q = squad(s); if (q) return q; }
    return numbered(s);
}

/* 訳文の途中にゲームが差し込んだ名前: 「名は Shunsei Maru, Taijun Maru」 */
static int alnum(wchar_t c) { return dig(c) || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static const wchar_t *embed(const wchar_t *s)
{
    static wchar_t T[600]; wchar_t b[56]; const wchar_t *e, *f, *j; int i, k = 0, jp = 0, hit = 0;
    for (i = 0; s[i]; i++) { if (s[i] >= 0x3000) jp = 1; if (i > 460) return 0; }
    if (!jp) return 0;
    while (*s && k < 520) {
        if (!alnum(*s)) { T[k++] = *s++; continue; }
        for (e = f = s; alnum(*e) || *e == ' ' || *e == '.' || *e == '\'' || *e == '-'; e++) if (alnum(*e)) f = e + 1;
        i = (int)(f - s); j = 0;
        if (i > 2 && i < 50) { memcpy(b, s, i * 2); b[i] = 0; j = name_find1(b); if (j && (wcsstr(j, b) || wcslen(j) > 40)) j = 0; }
        if (j) {
            if (k && T[k - 1] == ' ' && !(k > 1 && T[k - 2] < 0x100)) k--;
            wcscpy(T + k, j); k += (int)wcslen(j); hit = 1; s = f;
            if (*s == ',' && s[1] == ' ' && alnum(s[2])) { T[k++] = 0x3001; s += 2; }
        } else { if (k + i > 560) return 0; memcpy(T + k, s, i * 2); k += i; s = f; }
    }
    if (*s || !hit) return 0;
    T[k] = 0; return T;
}
const wchar_t *name_find(const wchar_t *s)
{
    static wchar_t T[128]; const wchar_t *q = name_find1(s), *l, *r;
    if (!q && (q = embed(s)) != 0) return q;
    if (q || !(l = wcschr(s, '\n')) || wcslen(s) > 90) return q;       /* 結果画面の「題名（改行）月 日, 年.」 */
    if (!wcschr(l + 1, 0x6708) || !(r = name_find1(l + 1)) || !wcschr(r, 0x5e74)) return 0;
    swprintf(T, 128, L"%.*s%s", (int)(l + 1 - s), s, r); return T;
}
