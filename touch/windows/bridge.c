// SPDX-License-Identifier: MIT
/* Freestanding ARM64 Windows ABI. No CRT or external runtime DLLs. */
typedef unsigned int U;
typedef unsigned long long P;
typedef void *H;
typedef const unsigned short *W;
typedef struct { U lo; int hi; } Luid;
typedef struct { U count; Luid id; U attributes; } Token;
typedef struct { U type, pad; int x,y; U data, flags, time; P extra; } Input;
_Static_assert(sizeof(Input)==40 && sizeof(Token)==16, "ARM64 ABI");
#define API __declspec(dllimport)
API int OpenProcessToken(H,U,H*);
API int LookupPrivilegeValueW(W,W,Luid*);
API int AdjustTokenPrivileges(H,int,Token*,U,void*,void*);
API int CloseHandle(H);
API U GetLastError(void);
API U GetFirmwareEnvironmentVariableW(W,W,void*,U);
API void Sleep(U);
API U SendInput(U,Input*,int);
API void ExitProcess(U);
API int QueryPerformanceCounter(P*);
API int QueryPerformanceFrequency(P*);
API H CreateThread(void*,P,U (*)(void*),void*,U,U*);

static P frequency;
static U adaptive=1, polls;
static P spent;
#include "panel.h"

static int enable(void)
{
	H h;
	Token t;
	t.count=1;
	t.attributes=2;
	if (!OpenProcessToken((H)-1,0x28,&h)) return 0;
	int ok=LookupPrivilegeValueW(0,L"SeSystemEnvironmentPrivilege",&t.id) &&
		AdjustTokenPrivileges(h,0,&t,0,0,0) && !GetLastError();
	CloseHandle(h);
	return ok;
}

void start(void)
{
	if (!enable()) ExitProcess(1);
	QueryPerformanceFrequency(&frequency);
	H ui=CreateThread(0,0,panel,0,0,0);
	if (ui) CloseHandle(ui);
	Input m={0};
	U down=0, idle=0;
	for (;;) {
		U s[4];
		P before,after;
		QueryPerformanceCounter(&before);
		U n=GetFirmwareEnvironmentVariableW(L"VinceTouch",
			L"{74168d18-670d-4d2a-863d-69c403e5a182}",s,sizeof(s));
		QueryPerformanceCounter(&after);
		__atomic_fetch_add(&spent,after-before,__ATOMIC_RELAXED);
		__atomic_fetch_add(&polls,1,__ATOMIC_RELAXED);
		int active=n==16 && s[0]==1 && s[1]==1 && s[2]<1080 && s[3]<2160;
		if (active) {
			int x=(s[2]*65535+539)/1079, y=(s[3]*65535+1079)/2159;
			if (!down || x!=m.x || y!=m.y) {
				m.x=x; m.y=y; m.flags=0x8001 | (down ? 0 : 2);
				if (SendInput(1,&m,sizeof(m))) down=1;
			}
		} else if (down) {
			m.flags=4;
			if (SendInput(1,&m,sizeof(m))) down=0;
		}
		if (active) idle=0;
		else if (idle<64) ++idle;
		U delay=16;
		if (__atomic_load_n(&adaptive,__ATOMIC_RELAXED))
			delay=active ? 10 : idle>=64 ? 30 : 16;
		Sleep(n==16 ? delay : 250);
	}
}
