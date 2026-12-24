/* テスト版だけの機能（BPJP_TEST）
 *  窓の名前を「BPJP-TEST <pid>」にする。BSPacific_JP\cmd.txt の命令を実行する。Present でバックバッファを BMP に保存する */
#ifdef BPJP_TEST
#define COBJMACROS
#include "bpjp.h"
#include <winsock.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <intrin.h>
#include "minhook/include/MinHook.h"
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "ole32.lib")

int g_en; static int g_exe_up; char g_level[16]; static wchar_t g_want[64]; static volatile int g_hit, g_new; static HWND g_hwnd; static char g_title[64]; static FILE *g_log, *g_drawn; static CRITICAL_SECTION g_cs;
void glog(const char *fmt, ...)
{
    va_list a; EnterCriticalSection(&g_cs);
    if (!g_log) { char p[MAX_PATH]; sprintf(p, "%slog.txt", g_dir); g_log = fopen(p, "w"); }
    if (g_log) { fprintf(g_log, "%lu ", GetTickCount()); va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc(10, g_log); fflush(g_log); }
    LeaveCriticalSection(&g_cs);
}
static volatile LONG g_shot; static char g_name[MAX_PATH]; static volatile LONG g_frames; static volatile int g_quiet;

/* ---- 窓 ---- */
static HWND(WINAPI *o_CWEA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_CWEA(DWORD ex, LPCSTR cls, LPCSTR name, DWORD st, int x, int y, int w, int h, HWND par, HMENU m, HINSTANCE hi, LPVOID p)
{
    HWND r;
    glog("CreateWindow %s %s %x", HIWORD(cls) ? cls : "#", name ? name : "", st); if (g_hwnd || par || !name || !(st & (WS_CAPTION | WS_POPUP)) || !g_exe_up) return o_CWEA(ex, cls, name, st, x, y, w, h, par, m, hi, p);
    r = o_CWEA((ex | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW) & ~WS_EX_TOPMOST, cls, g_title, WS_POPUP, -6000, 0, 1024, 768, par, m, hi, p);
    ShowWindow(r, SW_SHOWNOACTIVATE);
    glog("window %s %dx%d st %x", name, w, h, st); g_hwnd = r; return r;
}
static int WINAPI h_MB(HWND w, LPCSTR t, LPCSTR c, UINT f) { glog("MessageBox [%s] %s", c ? c : "", t); return (f & 15) == MB_YESNO ? IDYES : IDOK; }

static BOOL WINAPI h_MW(HWND w, int x, int y, int cx, int cy, BOOL r) { glog("MoveWindow %d %d %d %d", x, y, cx, cy); return TRUE; }
/* 自分の音だけ消す */
#include <mmdeviceapi.h>
#include <audiopolicy.h>
static const GUID C_MMDE = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, I_MMDE = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } }, I_ASM = { 0xBFA971F1, 0x4D5E, 0x40BB, { 0x93, 0x5E, 0x96, 0x70, 0x39, 0xBF, 0xBE, 0xE4 } };
static DWORD WINAPI mute_th(LPVOID z)
{
    IMMDeviceEnumerator *e = 0; IMMDevice *d = 0; IAudioSessionManager *m = 0; ISimpleAudioVolume *v = 0; HRESULT r;
    CoInitializeEx(0, 0); r = CoCreateInstance(&C_MMDE, 0, 1, &I_MMDE, (void **)&e);
    if (r >= 0) r = IMMDeviceEnumerator_GetDefaultAudioEndpoint(e, 0, 0, &d); if (r >= 0) r = IMMDevice_Activate(d, &I_ASM, 1, 0, (void **)&m);
    if (r >= 0) r = IAudioSessionManager_GetSimpleAudioVolume(m, 0, 0, &v); if (r >= 0) r = ISimpleAudioVolume_SetMute(v, 1, 0); glog("mute %x", r);
    for (; v;) { Sleep(500); ISimpleAudioVolume_SetMute(v, 1, 0); } return 0;
}
/* ---- D3D9 ---- */
#include <d3d9.h>
static void do_shot(IDirect3DDevice9 *dev)
{
    IDirect3DSurface9 *bb = 0, *rt = 0, *sy = 0; D3DSURFACE_DESC d; D3DLOCKED_RECT l; FILE *f; UINT y; HRESULT r;
    if (IDirect3DDevice9_GetBackBuffer(dev, 0, 0, 0, &bb) < 0) { glog("shot: bb"); return; }
    IDirect3DSurface9_GetDesc(bb, &d);
    if (d.MultiSampleType && IDirect3DDevice9_CreateRenderTarget(dev, d.Width, d.Height, d.Format, 0, 0, 0, &rt, 0) >= 0) IDirect3DDevice9_StretchRect(dev, bb, 0, rt, 0, D3DTEXF_NONE);
    r = IDirect3DDevice9_CreateOffscreenPlainSurface(dev, d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sy, 0);
    if (r >= 0) r = IDirect3DDevice9_GetRenderTargetData(dev, rt ? rt : bb, sy);
    if (r >= 0 && IDirect3DSurface9_LockRect(sy, &l, 0, D3DLOCK_READONLY) >= 0) {
        if ((f = fopen(g_name, "wb"))) {
            BITMAPFILEHEADER fh = { 0 }; BITMAPINFOHEADER ih = { sizeof ih };
            fh.bfType = 0x4d42; fh.bfOffBits = 54; fh.bfSize = 54 + d.Width * d.Height * 4; ih.biWidth = d.Width; ih.biHeight = -(LONG)d.Height; ih.biPlanes = 1; ih.biBitCount = 32;
            fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); for (y = 0; y < d.Height; y++) fwrite((char *)l.pBits + y * l.Pitch, 4, d.Width, f); fclose(f);
        }
        IDirect3DSurface9_UnlockRect(sy);
    } else glog("shot: %x fmt %d", r, d.Format);
    if (sy) IDirect3DSurface9_Release(sy); if (rt) IDirect3DSurface9_Release(rt); IDirect3DSurface9_Release(bb);
}
#define V(o, i) (((void ***)(o))[0][i])
static HRESULT(WINAPI *o_Pres)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
static HRESULT WINAPI h_Pres(IDirect3DDevice9 *d, const RECT *a, const RECT *b, HWND w, const RGNDATA *r)
{
    InterlockedIncrement(&g_frames); if (g_shot) { do_shot(d); g_shot = 0; }
    return o_Pres(d, a, b, w, r);
}
static void fixpp(D3DPRESENT_PARAMETERS *p) { glog("PP %ux%u fmt %d win%d iv%x ms%d", p->BackBufferWidth, p->BackBufferHeight, p->BackBufferFormat, p->Windowed, p->PresentationInterval, p->MultiSampleType); p->Windowed = TRUE; p->FullScreen_RefreshRateInHz = 0; p->PresentationInterval = 1; if (!p->BackBufferFormat || p->BackBufferFormat == 23) p->BackBufferFormat = 22; }
static HRESULT(WINAPI *o_Reset)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
static HRESULT WINAPI h_Reset(IDirect3DDevice9 *d, D3DPRESENT_PARAMETERS *p) { HRESULT r; fixpp(p); r = o_Reset(d, p); glog("Reset %x", r); return r; }
static HRESULT(WINAPI *o_CD)(IDirect3D9 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice9 **);
static HRESULT WINAPI h_CD(IDirect3D9 *s, UINT ad, D3DDEVTYPE t, HWND w, DWORD fl, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice9 **dev)
{
    HRESULT r; fixpp(pp); r = o_CD(s, ad, t, w, fl, pp, dev); glog("CreateDevice %x", r);
    if (r >= 0 && !o_Pres) { MH_CreateHook(V(*dev, 17), h_Pres, (void **)&o_Pres); MH_CreateHook(V(*dev, 16), h_Reset, (void **)&o_Reset); MH_EnableHook(MH_ALL_HOOKS); }
    return r;
}
static IDirect3D9 *(WINAPI *o_D9)(UINT);
static IDirect3D9 *WINAPI h_D9(UINT v) { IDirect3D9 *d = o_D9(v); if (d && !o_CD) { MH_CreateHook(V(d, 16), h_CD, (void **)&o_CD); MH_EnableHook(MH_ALL_HOOKS); } glog("D3D9 %p", d); return d; }

/* ---- 入力 ---- */
static volatile int g_k[256], g_mb[3]; static volatile LONG g_rx, g_ry, g_rz; typedef struct { DWORD o, d; } Ev; static Ev g_kq[256], g_mq[256]; static volatile LONG g_kn, g_mn;
static void qp(Ev *q, volatile LONG *n, DWORD o, DWORD d) { EnterCriticalSection(&g_cs); if (*n < 256) { q[*n].o = o; q[*n].d = d; (*n)++; } LeaveCriticalSection(&g_cs); }
static IDirectInputDevice8A *g_kbd, *g_mouse;
static HRESULT(WINAPI *o_GDS)(IDirectInputDevice8A *, DWORD, LPVOID); static HRESULT(WINAPI *o_GDD)(IDirectInputDevice8A *, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
static HRESULT(WINAPI *o_SCL)(IDirectInputDevice8A *, HWND, DWORD); static HRESULT(WINAPI *o_ACQ)(IDirectInputDevice8A *);
static HRESULT WINAPI h_GDS(IDirectInputDevice8A *d, DWORD n, LPVOID p)
{
    { static int c; if (c++ < 6 || c % 3000 == 0) glog("GDS %p kbd %p n %d #%d", d, g_kbd, n, c); }
    memset(p, 0, n);
    if (n == 256) { int i; for (i = 0; i < 256; i++) if (g_k[i]) ((uint8_t *)p)[i] = 0x80; }
    else if (n == sizeof(DIMOUSESTATE) || n == sizeof(DIMOUSESTATE2)) { DIMOUSESTATE *m = p; m->lX = InterlockedExchange(&g_rx, 0); m->lY = InterlockedExchange(&g_ry, 0); m->lZ = InterlockedExchange(&g_rz, 0); if (g_mb[0]) m->rgbButtons[0] = 0x80; if (g_mb[1]) m->rgbButtons[1] = 0x80; }
    return DI_OK;
}
static HRESULT WINAPI h_GDD(IDirectInputDevice8A *d, DWORD sz, LPDIDEVICEOBJECTDATA od, LPDWORD in, DWORD fl)
{
    Ev *q = d == g_kbd ? g_kq : g_mq; volatile LONG *n = d == g_kbd ? &g_kn : &g_mn; DWORD cap = in ? *in : 0, i = 0;
    { static int c; if (c++ < 6 || c % 3000 == 0) glog("GDD %p kbd %p cap %d fl %x q %d #%d", d, g_kbd, cap, fl, *n, c); }
    EnterCriticalSection(&g_cs);
    if (od) for (; i < cap && (LONG)i < *n; i++) { DIDEVICEOBJECTDATA *e = (void *)((char *)od + i * sz); memset(e, 0, sz); e->dwOfs = q[i].o; e->dwData = q[i].d; e->dwTimeStamp = GetTickCount(); }
    if (!(fl & DIGDD_PEEK)) { if (!od) *n = 0; else { memmove(q, q + i, (*n - i) * sizeof *q); *n -= i; } }
    if (in) *in = i;
    LeaveCriticalSection(&g_cs); return DI_OK;
}
static HRESULT WINAPI h_SCL(IDirectInputDevice8A *d, HWND w, DWORD f) { glog("SCL %p %x", d, f); o_SCL(d, w, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE); return DI_OK; }
static HRESULT WINAPI h_ACQ(IDirectInputDevice8A *d) { static int c; if (c++ < 6) glog("ACQ %p ret %p", d, _ReturnAddress()); static IDirectInputDevice8A *a[8]; int i; for (i = 0; i < 8 && a[i]; i++) if (a[i] == d) return S_FALSE; if (i < 8) a[i] = d; return DI_OK; }
static HRESULT(WINAPI *o_POLL)(IDirectInputDevice8A *); static HRESULT WINAPI h_POLL(IDirectInputDevice8A *d) { return DI_OK; }
static HRESULT(WINAPI *o_DICD)(IDirectInput8A *, REFGUID, LPDIRECTINPUTDEVICE8A *, LPUNKNOWN);
static HRESULT WINAPI h_DICD(IDirectInput8A *s, REFGUID g, LPDIRECTINPUTDEVICE8A *dev, LPUNKNOWN u)
{
    HRESULT r = o_DICD(s, g, dev, u);
    if (r >= 0 && dev && *dev) {
        if (IsEqualGUID(g, &GUID_SysKeyboard)) g_kbd = *dev; if (IsEqualGUID(g, &GUID_SysMouse)) g_mouse = *dev;
        glog("DI device kbd %d mouse %d", g_kbd == *dev, g_mouse == *dev);
        if (!o_GDS) { int r1 = MH_CreateHook(V(*dev, 13), h_SCL, (void **)&o_SCL), r2 = MH_CreateHook(V(*dev, 7), h_ACQ, (void **)&o_ACQ), r3 = MH_CreateHook(V(*dev, 9), h_GDS, (void **)&o_GDS), r4 = MH_CreateHook(V(*dev, 10), h_GDD, (void **)&o_GDD), r6 = MH_CreateHook(V(*dev, 25), h_POLL, (void **)&o_POLL), r5 = MH_EnableHook(MH_ALL_HOOKS); glog("DI hooks %d %d %d %d %d", r1, r2, r3, r4, r5); }
        glog("DI vt %p: %p %p %p %p", *(void **)*dev, V(*dev, 7), V(*dev, 9), V(*dev, 10), V(*dev, 13));
    }
    return r;
}
static HRESULT(WINAPI *o_DI8)(HINSTANCE, DWORD, REFIID, LPVOID *, LPUNKNOWN);
static HRESULT WINAPI h_DI8(HINSTANCE h, DWORD v, REFIID id, LPVOID *out, LPUNKNOWN u) { HRESULT r = o_DI8(h, v, id, out, u); if (r >= 0 && !o_DICD) { MH_CreateHook(V(*out, 3), h_DICD, (void **)&o_DICD); MH_EnableHook(MH_ALL_HOOKS); } return r; }
/* 通信の待ち受けは自分の機械の中だけにする（ファイアウォールの確認窓を出さない） */
static int(WINAPI *o_bind)(SOCKET, const struct sockaddr *, int);
static int WINAPI h_bind(SOCKET s, const struct sockaddr *a, int n) { struct sockaddr_in b; if (a && n >= sizeof b && a->sa_family == AF_INET) { memcpy(&b, a, sizeof b); b.sin_addr.s_addr = 0x0100007f; return o_bind(s, (struct sockaddr *)&b, n); } return o_bind(s, a, n); }

/* ---- 描いた文字の記録 ---- */
static void putw_(const wchar_t *p) { char u[8]; int n; for (; *p; p++) { if (*p == 10) { fputs("\\n", g_drawn); continue; } n = WideCharToMultiByte(CP_UTF8, 0, p, 1, u, 8, 0, 0); fwrite(u, 1, n, g_drawn); } }
static volatile LONG g_calls;
/* drawn.txt: 幅 行数 折返しか 実際の幅(最大の行) 位置x y 高さ 原文 折った文 */
typedef uint8_t *(__fastcall *Gl)(void *, void *, int);
void test_text(const wchar_t *s, const wchar_t *o, int w, int lines, const float *self)
{
    static uint32_t seen[65536]; uint32_t v = 2166136261u; const wchar_t *p; float x = 0, mx = 0; const uint8_t *S = (const uint8_t *)self;
    InterlockedIncrement(&g_calls); if (g_want[0] && (wcsstr(o, g_want) || wcsstr(s, g_want))) g_hit = 1;
    for (p = s; *p; p++) v = (v ^ *p) * 16777619u; v ^= w * 31;
    if (seen[v & 65535] == v) return;
    seen[v & 65535] = v; g_new = 1; EnterCriticalSection(&g_cs);
    for (p = o; *p; p++) { if (*p == 10) x = 0; else { uint8_t *g = ((Gl)g_addr[S_GLYPH])(*(void **)(S + 0x108), 0, *p); if (g) x += *(uint16_t *)(g + 0x12) * self[0x1d8 / 4]; if (x > mx) mx = x; } }
    if (!g_drawn) { char z[MAX_PATH]; sprintf(z, "%sdrawn.txt", g_dir); g_drawn = fopen(z, "wb"); }
    if (g_drawn) { fprintf(g_drawn, "%d\t%d\t%d\t%.0f\t%.3f\t%.3f\t%.3f\t", w, lines, S[0xfc], mx, self[4], self[5], self[9]); putw_(s); fputc(9, g_drawn); if (wcscmp(s, o)) putw_(o); fputc(10, g_drawn); fflush(g_drawn); }
    LeaveCriticalSection(&g_cs);
}
/* ---- 命令 ---- */
static int dik(const char *n)
{
    static const struct { const char *n; int k; } T[] = { { "ret", 0x1c }, { "return", 0x1c }, { "esc", 1 }, { "up", 0xc8 }, { "down", 0xd0 }, { "left", 0xcb }, { "right", 0xcd }, { "space", 0x39 }, { "tab", 0xf }, { "bs", 0xe }, { "lctrl", 0x1d }, { "lshift", 0x2a }, { "del", 0xd3 } };
    static const char *row = "1234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./"; int i;
    for (i = 0; i < 13; i++) if (!strcmp(T[i].n, n)) return T[i].k;
    if (n[0] == 'f' && n[1]) return 0x3a + atoi(n + 1);
    if (!n[1]) for (i = 0; i < 52; i++) if (row[i] == n[0]) return i + 2;
    return (int)strtol(n, 0, 16);
}
static void vkey(int k, int dn) { UINT vk = MapVirtualKeyA(k & 0x7f, 3); if (k & 0x80) { if (k == 0xc8) vk = VK_UP; if (k == 0xd0) vk = VK_DOWN; if (k == 0xcb) vk = VK_LEFT; if (k == 0xcd) vk = VK_RIGHT; if (k == 0xd3) vk = VK_DELETE; } g_k[k] = dn; qp(g_kq, &g_kn, k, dn ? 0x80 : 0); PostMessageA(g_hwnd, dn ? WM_KEYDOWN : WM_KEYUP, vk, 1 | (k & 0x7f) << 16 | (k & 0x80 ? 1 << 24 : 0) | (dn ? 0 : 0xC0000000)); }
static void mbtn(int b, int dn) { g_mb[b] = dn; qp(g_mq, &g_mn, DIMOFS_BUTTON0 + b, dn ? 0x80 : 0); PostMessageA(g_hwnd, b ? (dn ? WM_RBUTTONDOWN : WM_RBUTTONUP) : (dn ? WM_LBUTTONDOWN : WM_LBUTTONUP), 0, 0); }
static DWORD WINAPI th(LPVOID z)
{
    char p[MAX_PATH], d[MAX_PATH]; static char l[600]; sprintf(p, "%scmd.txt", g_dir); sprintf(d, "%scmd.done", g_dir);
    for (;;) {
        FILE *f; Sleep(15); if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES || !(f = fopen(p, "r"))) continue;
        while (fgets(l, sizeof l, f)) {
            char c[32] = "", a[300] = ""; int x, y = 0, i; sscanf(l, "%31s %299s %d", c, a, &y); x = atoi(a);
            if (!strcmp(c, "shot")) { sprintf(g_name, "%s%s.bmp", g_dir, a); g_shot = 1; for (i = 0; i < 500 && g_shot; i++) Sleep(10); }
            else if (!strcmp(c, "key")) { int k = dik(a); vkey(k, 1); Sleep(y ? y : 90); vkey(k, 0); Sleep(90); }
            else if (!strcmp(c, "down")) vkey(dik(a), 1);
            else if (!strcmp(c, "up")) vkey(dik(a), 0);
            else if (!strcmp(c, "type")) { for (i = 0; a[i]; i++) { int k = dik((char[2]){ a[i], 0 }); vkey(k, 1); PostMessageA(g_hwnd, WM_CHAR, a[i], 1); Sleep(60); vkey(k, 0); Sleep(60); } }
            else if (!strcmp(c, "click")) { mbtn(x, 1); Sleep(y ? y : 100); mbtn(x, 0); Sleep(80); }
            else if (!strcmp(c, "mdown")) mbtn(x, 1);
            else if (!strcmp(c, "mup")) mbtn(x, 0);
            else if (!strcmp(c, "mrel")) { g_rx += x; g_ry += y; qp(g_mq, &g_mn, DIMOFS_X, x); qp(g_mq, &g_mn, DIMOFS_Y, y); Sleep(50); }
            else if (!strcmp(c, "active")) { PostMessageA(g_hwnd, WM_ACTIVATEAPP, 1, 0); PostMessageA(g_hwnd, WM_ACTIVATE, 1, 0); PostMessageA(g_hwnd, WM_SETFOCUS, 0, 0); }
            else if (!strcmp(c, "wait")) Sleep(x);
            else if (!strcmp(c, "peek")) { uint32_t v = strtoul(a, 0, 16); for (i = 0; i <= y; i++) glog("peek %x = %x %f", v + i * 4, IsBadReadPtr((void *)(v + i * 4), 4) ? 0 : *(uint32_t *)(v + i * 4), IsBadReadPtr((void *)(v + i * 4), 4) ? 0 : *(float *)(v + i * 4)); }
            else if (!strcmp(c, "poke")) { uint32_t v = strtoul(a, 0, 16); if (!IsBadWritePtr((void *)v, 4)) *(uint32_t *)v = y; }
            else if (!strcmp(c, "until") || !strcmp(c, "press")) {   /* 文字が描かれるまで待つ／押し続ける */
                char *q = strrchr(l, ' ') + 1; int t0 = GetTickCount(), lim = c[0] == 'p' ? 25000 : 6000, k = c[0] == 'p' ? dik(a) : 0, tk = 0;
                q[strcspn(q, "\r\n")] = 0; g_hit = 0; MultiByteToWideChar(CP_UTF8, 0, q, -1, g_want, 60);
                while (!g_hit && (int)GetTickCount() - t0 < lim) { if (k && (int)GetTickCount() - tk > 900) { vkey(k, 1); Sleep(80); vkey(k, 0); tk = GetTickCount(); } Sleep(20); }
                glog("%s %s %d %d", c, q, g_hit, (int)GetTickCount() - t0); g_want[0] = 0; if (!g_hit) { glog("待ち切れない: %s", q); break; } Sleep(350);
            }
            else if (!strcmp(c, "auto")) {   /* 新しい日本語が出るたびに撮る: auto 接頭辞 ミリ秒 */
                static int no; int t0 = GetTickCount();
                while ((int)GetTickCount() - t0 < y && no < 60) { if (g_new) { Sleep(260); g_new = 0; sprintf(g_name, "%s%s%02d.bmp", g_dir, a, no++); g_shot = 1; for (i = 0; i < 300 && g_shot; i++) Sleep(10); } Sleep(20); }
            }
            else if (!strcmp(c, "copy")) { uint32_t v1 = 0, v2 = 0; sscanf(l, "copy %x %x", &v1, &v2); if (!IsBadReadPtr((void *)v1, 40) && !IsBadWritePtr((void *)v2, 40)) memcpy((void *)v2, (void *)v1, 40); }
            else if (!strcmp(c, "note")) glog("note %s calls %ld frames %ld", l, g_calls, g_frames);
        }
        fclose(f); remove(p); f = fopen(d, "w"); if (f) { fprintf(f, "%ld", g_frames); fclose(f); }
    }
}
static LONG WINAPI veh(EXCEPTION_POINTERS *x)
{
    static int n; uint32_t *sp = (uint32_t *)x->ContextRecord->Esp; int i, k = 0; char u[900], mn[MAX_PATH] = ""; HMODULE m = 0; DWORD c = x->ExceptionRecord->ExceptionCode;
    if ((c != 0xc0000005 && c != 0xc0000094 && c != 0xc000001d && c != 0x80000003) || n++ > 12) return 0; u[0] = 0;
    GetModuleHandleExA(6, (LPCSTR)x->ContextRecord->Eip, &m); if (m) GetModuleFileNameA(m, mn, MAX_PATH);
    for (i = 0; i < 400 && k < 800; i++) if (!IsBadReadPtr(sp + i, 4) && sp[i] > 0x401000 && sp[i] < 0xa60000) k += sprintf(u + k, "%x ", sp[i]);
    glog("EXC %x eip %x (%s+%x) addr %x eax %x ecx %x | %s", c, x->ContextRecord->Eip, mn, x->ContextRecord->Eip - (DWORD)m, x->ExceptionRecord->ExceptionInformation[1], x->ContextRecord->Eax, x->ContextRecord->Ecx, u); return 0;
}
static void hk(const char *dll, const char *fn, void *h, void **o) { void *p = GetProcAddress(LoadLibraryA(dll), fn); int r = p ? MH_CreateHook(p, h, o) : -1; if (r) glog("hook %s %d", fn, r); }
static BOOL(WINAPI *o_SF)(HWND, LPSTR, int, BOOL);
static BOOL WINAPI h_SF(HWND w, LPSTR p, int id, BOOL c) { BOOL r = o_SF(w, p, id, c); char q[MAX_PATH]; if (GetEnvironmentVariableA("BPJP_HOME", q, MAX_PATH) && ((id & 0xff) == 5 || (id & 0xff) == 0x1a || (id & 0xff) == 0x1c || (id & 0xff) == 0x2e)) { CreateDirectoryA(q, 0); strcpy(p, q); r = TRUE; } glog("folder %x %s", id, p); return r; }
static HWND WINAPI h_gaw(void) { return g_hwnd; }
static BOOL WINAPI h_gks(PBYTE p) { int i; memset(p, 0, 256); for (i = 0; i < 128; i++) if (g_k[i]) { UINT v = MapVirtualKeyA(i, 3); if (v < 256) p[v] = 0x80; } return TRUE; }
static BOOL WINAPI h_true(void) { return TRUE; }
static UCHAR WINAPI h_pwr(UINT a, void *b, void *c) { return 1; }
static BOOL(WINAPI *o_SW)(HWND, int); static BOOL WINAPI h_SW(HWND w, int s) { return w == g_hwnd ? o_SW(w, SW_SHOWNOACTIVATE) : o_SW(w, s); }
static BOOL(WINAPI *o_SWP)(HWND, HWND, int, int, int, int, UINT); static BOOL WINAPI h_SWP(HWND w, HWND a, int x, int y, int cx, int cy, UINT f) { if (w == g_hwnd) { glog("SetWindowPos %d %d %d %d %x", x, y, cx, cy, f); return o_SWP(w, 0, x, y, cx, cy, f | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE); } return o_SWP(w, a, x, y, cx, cy, f); }
static DWORD(WINAPI *o_XI)(DWORD, void *); static DWORD WINAPI h_XI(DWORD a, void *b) { return 1167; }
static void(WINAPI *o_EP)(UINT); static void WINAPI h_EP(UINT c) { uint32_t *sp = (uint32_t *)&c; int i, k = 0; char u[1200]; u[0] = 0; for (i = -1; i < 500 && k < 1100; i++) if (!IsBadReadPtr(sp + i, 4) && sp[i] > 0x401000 && sp[i] < 0xce2000) k += sprintf(u + k, "%x ", sp[i]); glog("ExitProcess %x | %s", c, u); o_EP(c); }
static HANDLE(WINAPI *o_CM)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
static HANDLE WINAPI h_CM(LPSECURITY_ATTRIBUTES a, BOOL b, LPCSTR n) { char q[300]; if (n && strstr(n, "MidwayThread")) { sprintf(q, "%s%lu", n, GetCurrentProcessId()); n = q; } return o_CM(a, b, n); }
static int(WINAPI *o_MBW)(HWND, LPCWSTR, LPCWSTR, UINT); static int WINAPI h_MBW(HWND w, LPCWSTR t, LPCWSTR c, UINT f) { glog("MessageBoxW %ls | %ls", c, t); return (f & 15) == 4 ? IDYES : IDOK; }
static HANDLE(WINAPI *o_NP)(LPCWSTR, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPSECURITY_ATTRIBUTES);
static HANDLE WINAPI h_NP(LPCWSTR n, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f, LPSECURITY_ATTRIBUTES s) { HANDLE h = o_NP(n, a, b, c, d, e, f, s); DWORD x = GetLastError(); glog("pipe %ls %x %x -> %p %d", n, a, b, h, x); SetLastError(x); return h; }
static HANDLE(WINAPI *o_CFW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static HANDLE WINAPI h_CFW(LPCWSTR n, DWORD a, DWORD b, LPSECURITY_ATTRIBUTES s, DWORD c, DWORD d, HANDLE t) { HANDLE h; h = o_CFW(n, a, b, s, c, d, t); if (h == INVALID_HANDLE_VALUE || (n && wcsstr(n, L"pipe"))) { DWORD x = GetLastError(); glog("CreateFileW %ls -> %p %d", n, h, x); SetLastError(x); } return h; }
void test_init(void)
{
    static void *o; InitializeCriticalSection(&g_cs); g_en = GetEnvironmentVariableA("BPJP_EN", 0, 0) != 0; g_exe_up = 1; sprintf(g_title, "BPJP-TEST %lu", GetCurrentProcessId());
    AddVectoredExceptionHandler(1, veh); MH_Initialize();
    hk("user32.dll", "CreateWindowExA", h_CWEA, (void **)&o_CWEA); hk("user32.dll", "MessageBoxA", h_MB, &o); hk("user32.dll", "GetActiveWindow", h_gaw, &o); hk("user32.dll", "GetForegroundWindow", h_gaw, &o); hk("user32.dll", "GetFocus", h_gaw, &o); hk("user32.dll", "GetKeyboardState", h_gks, &o); hk("user32.dll", "ShowWindow", h_SW, (void **)&o_SW); hk("user32.dll", "SetWindowPos", h_SWP, (void **)&o_SWP);
    hk("kernel32.dll", "CreateNamedPipeW", h_NP, (void **)&o_NP); hk("kernel32.dll", "CreateFileW", h_CFW, (void **)&o_CFW); hk("kernel32.dll", "CreateMutexA", h_CM, (void **)&o_CM); hk("user32.dll", "MessageBoxW", h_MBW, (void **)&o_MBW);
    hk("shell32.dll", "SHGetSpecialFolderPathA", h_SF, (void **)&o_SF); hk("powrprof.dll", "SetActivePwrScheme", h_pwr, &o);
    hk("d3d9.dll", "Direct3DCreate9", h_D9, (void **)&o_D9); hk("dinput8.dll", "DirectInput8Create", h_DI8, (void **)&o_DI8); hk("ws2_32.dll", "bind", h_bind, (void **)&o_bind); hk("kernel32.dll", "ExitProcess", h_EP, (void **)&o_EP);
    CreateThread(0, 0, mute_th, 0, 0, 0); MH_EnableHook(MH_ALL_HOOKS); CreateThread(0, 0, th, 0, 0, 0); glog("start en %d", g_en);
}
#endif
