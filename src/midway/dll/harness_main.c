/* 試験の道具だけの DLL。配布版の winmm.dll をそのまま動かして撮影・操作するために、起動時に差し込む */
#include "bmjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
char g_dir[MAX_PATH]; void test_init(void);
uint8_t *load_file(const char *p, DWORD *n) { FILE *f = fopen(p, "rb"); uint8_t *b; if (!f) return 0; fseek(f, 0, 2); *n = ftell(f); rewind(f); b = malloc(*n + 2); fread(b, 1, *n, f); b[*n] = b[*n + 1] = 0; fclose(f); return b; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { if (why == 1) { char *p; GetModuleFileNameA(0, g_dir, MAX_PATH); p = strrchr(g_dir, '\\'); strcpy(p + 1, "BSMidway_JP\\"); test_init(); } return TRUE; }
