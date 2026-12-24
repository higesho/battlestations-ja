/* Battlestations: Midway 日本語化 DLL（winmm.dll の代理）
 *  ゲームのファイルは書き換えない。winmm.dll と BSMidway_JP を消せば英語に戻る。
 *  書き換える場所は固定の番地で持たず、exe が展開された後のメモリを署名と文字列で検索して決める（sigs.h）。
 *  見つからない版では何もしない（英語のまま動く）。
 */
#define SIGS_TABLE
#include "bmjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH];
uint32_t g_addr[S_COUNT];
CFA_t o_cfa;
static int g_state;             /* 0=まだ 1=動作中 2=何もしない */

uint8_t *load_file(const char *path, DWORD *n)
{
    HANDLE h = (o_cfa ? o_cfa : CreateFileA)(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); uint8_t *b; DWORD k = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    *n = GetFileSize(h, 0); b = (uint8_t *)malloc(*n + 4);
    if (b && (!ReadFile(h, b, *n, &k, 0) || k != *n)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) memset(b + *n, 0, 4);
    return b;
}

/* ---- 検索: 一致がちょうど 1 か所のときだけ採る ---- */
typedef struct { uint8_t *p; uint32_t n; } Range;
static Range g_rg[16]; static int g_nrg;
static void ranges(void)
{
    uint8_t *exe = (uint8_t *)GetModuleHandleA(0), *a = exe, *end = exe + ((IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew))->OptionalHeader.SizeOfImage;
    MEMORY_BASIC_INFORMATION m;
    g_nrg = 0;
    while (a < end && VirtualQuery(a, &m, sizeof m)) {
        uint8_t *e = (uint8_t *)m.BaseAddress + m.RegionSize; if (e > end) e = end;
        if (m.State == MEM_COMMIT && !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            if (g_nrg && g_rg[g_nrg - 1].p + g_rg[g_nrg - 1].n == a) g_rg[g_nrg - 1].n += (uint32_t)(e - a);
            else if (g_nrg < 16) { g_rg[g_nrg].p = a; g_rg[g_nrg++].n = (uint32_t)(e - a); }
        }
        a = e;
    }
}
static uint8_t *find1(const uint8_t *b, const uint8_t *m, int n, const char *name)
{
    int k, i, hits = 0; uint8_t *hit = 0;
    for (k = 0; k < g_nrg; k++) {
        uint8_t *c = g_rg[k].p, *e = c + g_rg[k].n - n;
        if (g_rg[k].n < (uint32_t)n) continue;
        for (; c <= e; c++) {
            if (*c != b[0] || c == b) continue;
            for (i = 1; i < n; i++) if (m[i] && c[i] != b[i]) break;
            if (i == n) { hit = c; if (++hits > 1) break; }
        }
    }
    glog("find %s: %d hits %p", name, hits, hit); (void)name;
    return hits == 1 ? hit : 0;
}
static uint8_t *sig_find(const Sig *g)
{
    static uint8_t b[256], m[256]; int n = 0; const char *p = g->pat;
    while (*p && n < 256) {
        if (*p == ' ') { p++; continue; }
        if (*p == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    return find1(b, m, n, g->name);
}
/* 文章ファイルのフォルダ名（"lockit/"）は .lan を開く所でだけ使われる。別名にすると、パックの中ではなく外のファイルを探しに来る */
static uint8_t *find_lockit(void)
{
    static uint8_t b[20], m[20]; static const char s[] = ".lan"; int i;
    for (i = 0; i < 4; i++) b[i] = s[i];
    memcpy(b + 8, "lockit/", 8); memset(m, 1, 16);
    return find1(b, m, 16, ".lan lockit/");
}

static int lang_english(void)
{
    char q[MAX_PATH], *p, *t; DWORD n; int r = 1; uint8_t *b;
    strcpy(q, g_dir); p = strrchr(q, '\\'); if (p) { *p = 0; p = strrchr(q, '\\'); } if (!p) return 1;
    strcpy(p + 1, "options.txt"); b = load_file(q, &n); if (!b) return 1;
    t = strstr((char *)b, "Language "); if (t && _strnicmp(t + 9, "english", 7)) r = 0;
    free(b); return r;
}
/* 字幕: 英語版の初期値は「切」で、ムービーの一部の行は「英語では出さない」と指定されている。
 * 初期値を「入」に、その指定を無効にする（オプションで切ることはできる）。見つからない所は飛ばす */
static void patches(void)
{
    int i; DWORD old; uint8_t *p;
    /* 設定の実体は、ここに来る前に「切」で作られている（push ecx / mov ecx, 実体 / …） */
    if ((p = (uint8_t *)g_addr[S_SETOBJ]) != 0) { p = *(uint8_t **)(p + 2); if (!IsBadWritePtr(p, 16) && *(uint32_t *)p && p[8] == 0 && p[9] == 1) p[8] = 1; glog("settings %p sub %d", p, p[8]); }
    for (i = 0; i < (int)(sizeof g_pat / sizeof *g_pat); i++) {
        if (!(p = sig_find(&g_pat[i].s)) || p[g_pat[i].off] != g_pat[i].from) continue;
        p += g_pat[i].off; if (!VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old)) continue;
        *p = g_pat[i].to; VirtualProtect(p, 1, old, &old); FlushInstructionCache(GetCurrentProcess(), p, 1);
    }
}
static void install(void)
{
    uint8_t *lk; int i; DWORD old;
    g_state = 2;
#ifdef BMJP_TEST
    if (g_en) { ranges(); for (i = 0; i < S_COUNT; i++) g_addr[i] = (uint32_t)sig_find(&g_sigs[i]); wrap_init(); return; }
#endif
    if (!lang_english() || !data_ok()) return;
    ranges();
    for (i = 0; i < S_COUNT; i++) if (!(g_addr[i] = (uint32_t)sig_find(&g_sigs[i])) && i != S_SETOBJ && i != S_LUALOAD) return;
    if (!(lk = find_lockit())) return;
    if (!wrap_init()) return;
    VirtualProtect(lk + 8, 8, PAGE_EXECUTE_READWRITE, &old); memcpy(lk + 8, "lockjp/", 7); VirtualProtect(lk + 8, 8, old, &old);
    patches(); voice_init();
    g_state = 1; glog("installed");
}

static HANDLE WINAPI h_cfa(LPCSTR path, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE t)
{
    HANDLE h = INVALID_HANDLE_VALUE;
    if (path && !g_state) {
        /* ゲーム自身が最初にファイルを開くのは、exe の展開が済んだ後 */
        size_t n = strlen(path); if (n > 5 && (!_stricmp(path + n - 5, ".mpkg") || !_stricmp(path + n - 5, ".mpak"))) install();
    }
    if (path && g_state == 1 && !(acc & GENERIC_WRITE)) h = virt_file(path);
#ifdef BMJP_TEST
    if (h != INVALID_HANDLE_VALUE) glog("virt %s", path);
#endif
    if (h == INVALID_HANDLE_VALUE) h = o_cfa(path, acc, sh, sa, disp, fl, t);
#ifdef BMJP_TEST
    { DWORD e = GetLastError(); glog("open %s %x %d", path ? path : "", acc, h != INVALID_HANDLE_VALUE); SetLastError(e); }
#endif
    return h;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        char *p; void *f; DisableThreadLibraryCalls(h); proxy_init();
        GetModuleFileNameA(h, g_dir, MAX_PATH - 40); p = strrchr(g_dir, '\\'); if (p) strcpy(p + 1, "BSMidway_JP\\");
        if (MH_Initialize() != MH_OK) return TRUE;
#ifdef BMJP_TEST
        test_init();
#endif
        f = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateFileA");
        if (f && MH_CreateHook(f, h_cfa, (void **)&o_cfa) == MH_OK) MH_EnableHook(f);
    }
    return TRUE;
}
