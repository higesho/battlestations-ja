/* Battlestations: Pacific 日本語化 DLL（winmm.dll の代理）
 *  ゲームのファイルは書き換えない。winmm.dll と BSPacific_JP を消せば英語に戻る。
 *  書き換える場所は固定の番地で持たず、メモリを署名で検索して決める（sigs.h）。
 *  見つからない版では何もしない（英語のまま動く）。
 */
#define SIGS_TABLE
#include "bpjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH], g_root[MAX_PATH];
uint32_t g_addr[S_COUNT];
CFA_t o_cfa;
static int g_state;             /* 0=まだ 1=動作中 2=何もしない */
static const uint8_t *g_key;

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
static uint8_t *g_text; static uint32_t g_ntext;
static uint8_t *sig_find(const Sig *g)
{
    static uint8_t b[256], m[256]; int n = 0, i, hits = 0; const char *p = g->pat; uint8_t *c, *e, *hit = 0;
    while (*p && n < 256) {
        if (*p == ' ') { p++; continue; }
        if (*p == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    for (c = g_text, e = c + g_ntext - n; c <= e; c++) {
        if (*c != b[0]) continue;
        for (i = 1; i < n; i++) if (m[i] && c[i] != b[i]) break;
        if (i == n) { hit = c; if (++hits > 1) break; }
    }
    glog("find %s: %d hits %p", g->name, hits, hit);
    return hits == 1 ? hit : 0;
}
static int find_all(void)
{
    uint8_t *exe = (uint8_t *)GetModuleHandleA(0); IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt); int i;
    g_text = exe + s->VirtualAddress; g_ntext = s->Misc.VirtualSize;
    for (i = 0; i < S_COUNT; i++) if (!(g_addr[i] = (uint32_t)sig_find(&g_sigs[i]))) return 0;
    g_key = *(const uint8_t **)(g_addr[S_KEY] + 5);              /* xor al,[edx+鍵] の番地 */
    return g_key > exe && g_key < exe + nt->OptionalHeader.SizeOfImage - 600;
}
/* 字幕の既定を「切」から「入」に変える。せりふが日本語で読めるように。「切」も保存されるようにするので、利用者が切ればそのまま残る */
static void subs_on(void)
{
    static const struct { Sig g; int at, n; uint8_t v[7]; } t[4] = {
        { { "SUB_INIT", "c6 46 08 01 88 5e 09 89 7e 0c c6 46 10 01" }, 0, 7, { 0x66, 0xc7, 0x46, 0x08, 0x01, 0x01, 0x90 } },
        { { "SUB_RESET", "b0 01 88 41 08 c6 41 09 00 c7 41 0c 02 00 00 00" }, 8, 1, { 1 } },
        { { "SUB_READ", "c7 00 03 00 00 00 c6 40 04 00 89 64 24 ?? 83 ec 08 8b c4 c7 00 03 00 00 00 89 64 24 ?? 8d 4f 09" }, 9, 1, { 1 } },
        { { "SUB_WRITE", "8a 47 09 88 44 24 14 8d 44 24 18 33 db 50 8d 4c 24 14 89 6c 24 1c 88 5c 24 20 89 6c 24 14 e8 ?? ?? ?? ?? 84 c0 75 1a" }, 37, 2, { 0x90, 0x90 } },
    };
    uint8_t *a[4]; int i; DWORD o;
    for (i = 0; i < 4; i++) if (!(a[i] = sig_find(&t[i].g))) return;
    for (i = 0; i < 4; i++) if (VirtualProtect(a[i] + t[i].at, t[i].n, PAGE_EXECUTE_READWRITE, &o)) { memcpy(a[i] + t[i].at, t[i].v, t[i].n); VirtualProtect(a[i] + t[i].at, t[i].n, o, &o); }
    FlushInstructionCache(GetCurrentProcess(), 0, 0);
}
static void install(void)
{
    g_state = 2;
    if (!find_all()) return;
#ifdef BPJP_TEST
    if (g_en) { wrap_init(); return; }
#endif
    if (!data_ok() || !wrap_init()) return;
    subs_on(); g_state = 1; glog("installed");
}

static HANDLE WINAPI h_cfa(LPCSTR path, DWORD acc, DWORD sh, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD fl, HANDLE t)
{
    HANDLE h = INVALID_HANDLE_VALUE; size_t n = path ? strlen(path) : 0;
    if (n > 8 && !(acc & GENERIC_WRITE)) {
        if (!_stricmp(path + n - 8, "bsp.mpkg")) { if (!g_state) install(); if (g_state == 1) h = make_pack(path, g_key); }
        else if (g_state == 1 && !_stricmp(path + n - 4, ".mws")) h = movie_sub(path);
    }
    if (h == INVALID_HANDLE_VALUE) h = o_cfa(path, acc, sh, sa, disp, fl, t);
#ifdef BPJP_TEST
    { DWORD e = GetLastError(); glog("open %s %x %d", path ? path : "", acc, h != INVALID_HANDLE_VALUE); SetLastError(e); }
#endif
    return h;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        char *p; void *f; DisableThreadLibraryCalls(h); proxy_init();
        GetModuleFileNameA(h, g_root, MAX_PATH - 40); p = strrchr(g_root, '\\'); if (p) p[1] = 0; sprintf(g_dir, "%sBSPacific_JP\\", g_root);
        if (MH_Initialize() != MH_OK) return TRUE;
#ifdef BPJP_TEST
        test_init();
#endif
        f = (void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateFileA");
        if (f && MH_CreateHook(f, h_cfa, (void **)&o_cfa) == MH_OK) MH_EnableHook(f);
    }
    return TRUE;
}
