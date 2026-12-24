/* 海軍兵学校の教官の語り。原作に字幕が無いので、台詞表のスクリプトを読む時に、メモリの上で字幕の指定を足す。
 *  voice.tsv: 音声の名前 TAB 開始秒 TAB 終了秒 TAB 訳（同じ音声の行は時刻の順）
 *  文章は make_lan が「tutvo.行番号」の鍵で訳表に入れる */
#include "bmjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"
static struct { char *v; double s, e; char *t; } *g_vo; static int g_nvo;
static void vo_load(void)
{
    char q[MAX_PATH]; DWORD n; char *b, *l, *nx, *f[3]; int c = 1, i; static int done;
    if (done) return; done = 1;
    sprintf(q, "%svoice.tsv", g_dir); b = (char *)load_file(q, &n); if (!b) return;
    for (l = b; *l; l++) if (*l == '\n') c++;
    g_vo = malloc((c + 1) * sizeof *g_vo); l = b; if (!memcmp(l, "\xef\xbb\xbf", 3)) l += 3;
    for (; l && *l; l = nx) {
        char *p = l; nx = strchr(l, '\n'); if (nx) { if (nx > l && nx[-1] == '\r') nx[-1] = 0; *nx++ = 0; }
        if (*l == '#') continue;
        for (i = 0; i < 3 && p; i++) { p = strchr(p, '\t'); if (p) { *p++ = 0; f[i] = p; } }
        if (!p) continue;
        g_vo[g_nvo].v = l; g_vo[g_nvo].s = atof(f[0]); g_vo[g_nvo].e = atof(f[1]); g_vo[g_nvo++].t = f[2];
    }
}
const char *voice_text(int i) { vo_load(); return i < g_nvo ? g_vo[i].t : 0; }

typedef const char *(__fastcall *Reader)(void *L, void *ud, size_t *sz);
typedef int(__fastcall *Load_t)(void *L, Reader r, void *ud, const char *name);
static Load_t o_load;
typedef struct { char *p; size_t n; } Buf;
static void put(Buf *b, const char *s, size_t n) { char *q = realloc(b->p, b->n + n + 1); if (!q) return; b->p = q; memcpy(q + b->n, s, n); b->n += n; q[b->n] = 0; }
static const char *__fastcall rd(void *L, void *ud, size_t *sz) { Buf *b = ud; (void)L; if (!(*sz = b->n)) return 0; b->n = 0; return b->p; }
static void add_subs(Buf *b)
{
    static const char K[] = "[\"voice\"]"; Buf o = { 0, 0 }; char *s = b->p, *p, *q, *e, t[96]; int i, k, hit = 0;
    if (!b->p || strlen(b->p) != b->n || !strstr(b->p, K)) return;
    vo_load();
    while ((p = strstr(s, K)) != 0) {
        put(&o, s, p - s); q = strchr(p + sizeof K - 1, '"'); e = q ? strchr(q + 1, '"') : 0; if (!e) { s = p; break; }
        for (i = k = 0; i < g_nvo; i++) if (strlen(g_vo[i].v) == (size_t)(e - q - 1) && !_strnicmp(g_vo[i].v, q + 1, e - q - 1)) {
            if (!k && o.p) {        /* 同じ項目にある開発中の英文（["text"]）は、字幕の前に一瞬出てしまうので外す */
                char *x = 0, *y = strrchr(o.p, '{'); if (y) x = strstr(y, "[\"text\"]"); if (x) { *x = 0; o.n = x - o.p; }
            }
            put(&o, "[\"subtitles\"]={", k++ ? 0 : 15); sprintf(t, "{\"tutvo.%d\",%.2f,%.2f},", i, g_vo[i].s, g_vo[i].e); put(&o, t, strlen(t));
        }
        if (k) { put(&o, "},", 2); hit++; }
        put(&o, p, e + 1 - p); s = e + 1;
    }
    put(&o, s, strlen(s)); glog("voice subs %d", hit);
    if (hit && o.p) { free(b->p); *b = o; } else free(o.p);
}
#ifdef BMJP_TEST
/* inj.txt「探す文 TAB 後ろに差し込む Lua」（結果画面などをすぐ出すため） */
static void inject(Buf *b)
{
    char q[MAX_PATH], *f, *l, *nx, *t, *p; DWORD n; Buf o;
    sprintf(q, "%sinj.txt", g_dir); f = (char *)load_file(q, &n); if (!f || !b->p) return;
    for (l = f; l && *l; l = nx) {
        nx = strchr(l, '\n'); if (nx) { if (nx > l && nx[-1] == '\r') nx[-1] = 0; *nx++ = 0; }
        if (!(t = strchr(l, '\t'))) continue; *t++ = 0; if (strlen(b->p) != b->n || !(p = strstr(b->p, l))) continue;
        p += strlen(l); o.p = 0; o.n = 0; put(&o, b->p, p - b->p); put(&o, t, strlen(t)); put(&o, p, strlen(p)); free(b->p); *b = o; glog("inject %s", l);
    }
    free(f);
}
#endif
static int __fastcall h_load(void *L, Reader r, void *ud, const char *name)
{
    Buf b = { 0, 0 }; size_t n; const char *c; int k; char *own;
    while ((c = r(L, ud, &n)) != 0 && n) put(&b, c, n);
    add_subs(&b);
#ifdef BMJP_TEST
    inject(&b);
#endif
    own = b.p; k = o_load(L, rd, &b, name); free(own); return k;
}
void voice_init(void) { void *f = (void *)g_addr[S_LUALOAD]; if (f && MH_CreateHook(f, h_load, (void **)&o_load) == MH_OK) MH_EnableHook(f); }
