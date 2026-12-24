#include <windows.h>
#include <stdio.h>
int main(int c, char **v) { STARTUPINFOA s = { sizeof s }; PROCESS_INFORMATION p; char q[600]; void *m; HANDLE t; DWORD x;
 s.dwFlags = 1; s.wShowWindow = 4; sprintf(q, "\"%s\"", v[1]); if (!CreateProcessA(0, q, 0, 0, 0, CREATE_SUSPENDED, 0, v[2], &s, &p)) return printf("NG %lu", GetLastError());
 m = VirtualAllocEx(p.hProcess, 0, 600, 0x3000, 4); WriteProcessMemory(p.hProcess, m, v[3], strlen(v[3]) + 1, 0);
 t = CreateRemoteThread(p.hProcess, 0, 0, (LPTHREAD_START_ROUTINE)LoadLibraryA, m, 0, 0); WaitForSingleObject(t, 20000); GetExitCodeThread(t, &x); ResumeThread(p.hThread); fprintf(stderr, "dll %lx\n", x); printf("%lu", p.dwProcessId); return 0; }
