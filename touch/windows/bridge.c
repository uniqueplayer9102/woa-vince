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

API void AcquireSRWLockExclusive(P*);
API void ReleaseSRWLockExclusive(P*);
static P frequency,lock;
static U adaptive=1;
#include "touchmap.h"
#include "timing.h"
static Timing window;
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
		U s[4]={0};
		P before,after;
		QueryPerformanceCounter(&before);
		U n=GetFirmwareEnvironmentVariableW(L"VinceTouch",
			L"{74168d18-670d-4d2a-863d-69c403e5a182}",s,sizeof(s));
		QueryPerformanceCounter(&after);
		AcquireSRWLockExclusive(&lock);
		record(&window,before,after);
		ReleaseSRWLockExclusive(&lock);
		int active=touch_active(n,s);
		if (active) {
			int x=touch_scale(s[2],TOUCH_XMAX), y=touch_scale(s[3],TOUCH_YMAX);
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
		U delay=touch_delay(__atomic_load_n(&adaptive,__ATOMIC_RELAXED),active,idle);
		Sleep(n==16 ? delay : 250);
	}
}
