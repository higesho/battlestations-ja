#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
#ifdef BMJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
void test_text(const wchar_t *src, const wchar_t *out, int w, int lines, const float *self);
extern int g_en;
#else
#define glog(...) ((void)0)
#endif
typedef HANDLE(WINAPI *CFA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern CFA_t o_cfa;
extern char g_dir[MAX_PATH];                                   /* ゲーム\BSMidway_JP\ */
extern uint32_t g_addr[S_COUNT];
uint8_t *load_file(const char *path, DWORD *n);
HANDLE virt_file(const char *path);                             /* data.c: 代わりに読ませるファイル。関係なければ INVALID_HANDLE_VALUE */
int data_ok(void);
int name_load(void);
const wchar_t *name_find(const wchar_t *s);                     /* 訳表に鍵のない、直書きの名前などの訳 */
int wrap_init(void);                                            /* wrap.c */
void voice_init(void);                                         /* voice.c: 教官の語りに字幕を足す */
const char *voice_text(int i);
