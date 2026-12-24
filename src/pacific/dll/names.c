/* 訳表に鍵のない、ミッションの中に直書きされた名前など（names.tsv: 英文 TAB 訳）。表示する時に置き換える */
#include "bpjp.h"
#include <stdio.h>
#include <string.h>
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
const wchar_t *name_find(const wchar_t *s)
{
    Nm k, *r; if (!g_n || !*s) return 0;
    k.e = (wchar_t *)s; r = (Nm *)bsearch(&k, g_nm, g_n, sizeof(Nm), cmp); return r ? r->j : 0;
}
/* 日付: ゲームは「月 日, 年」「月 日 - 年」の順に組み立てる。月が「12月」のときだけ「1941年12月7日」に並べ替える */
const wchar_t *date_fix(const wchar_t *s)
{
    static wchar_t o[40]; int m = 0, d = 0, y = 0, n = 0; const wchar_t *p = s;
    while (*p == ' ') p++;
    if (*p < '0' || *p > '9' || wcslen(p) > 24) return 0;
    if ((swscanf(p, L"%d\x6708 %d, %d%n", &m, &d, &y, &n) != 3 && (n = 0, swscanf(p, L"%d\x6708 %d - %d%n", &m, &d, &y, &n) != 3)) || !n) return 0;
    while (p[n] == ' ') n++;
    if (p[n] || m < 1 || m > 12 || d < 1 || d > 31 || y < 1900 || y > 2100) return 0;
    swprintf(o, 40, L"%d\x5e74%d\x6708%d\x65e5", y, m, d); return o;
}
