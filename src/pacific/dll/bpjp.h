#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
#ifdef BPJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
void test_text(const wchar_t *src, const wchar_t *out, int w, int lines, const float *self);
extern int g_en;
#else
#define glog(...) ((void)0)
#endif
typedef HANDLE(WINAPI *CFA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern CFA_t o_cfa;
extern char g_dir[MAX_PATH];                    /* ゲーム\BSPacific_JP\ */
extern char g_root[MAX_PATH];                   /* ゲーム\ */
extern uint32_t g_addr[S_COUNT];
uint8_t *load_file(const char *path, DWORD *n);
long zinflate(const uint8_t *in, size_t inlen, uint8_t *out, size_t outlen);
int data_ok(void);
HANDLE make_pack(const char *path, const uint8_t *key);         /* pack.c: bsp.mpkg に日本語の文章と字を足したもの */
HANDLE movie_sub(const char *path);                             /* pack.c: ムービーの字幕の時刻表 */
int name_load(void);
const wchar_t *name_find(const wchar_t *s);
const wchar_t *date_fix(const wchar_t *s);
int wrap_init(void);
