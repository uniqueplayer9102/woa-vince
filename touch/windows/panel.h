// SPDX-License-Identifier: MIT
// Win64 ABI. The UI owns its message loop so painting never blocks touch.
typedef struct { U length,load; P total,available,rest[5]; } Memory;
typedef struct { H hwnd; U id; P wp,lp; U time; int x,y; U reserved; } Message;
_Static_assert(sizeof(Memory)==64 && sizeof(Message)==48,"Win64 ABI");
API int GetSystemTimes(P*,P*,P*);
API U GetActiveProcessorCount(unsigned short);
API int GlobalMemoryStatusEx(Memory*);
API H CreateWindowExW(U,W,W,U,int,int,int,int,H,H,H,void*);
API H CreateFontW(int,int,int,int,int,U,U,U,U,U,U,U,U,W);
API int SetWindowTextW(H,W);
API int ShowWindow(H,int);
API P SendMessageW(H,U,P,P);
API int GetMessageW(Message*,H,U,U);
API P DispatchMessageW(Message*);
API P SetTimer(H,P,U,void*);

static unsigned short *number(unsigned short *p,P n)
{
	if (n>=10) p=number(p,n/10);
	*p++='0'+n%10;
	return p;
}

static unsigned short *label(unsigned short *p,W s)
{
	while (*s) *p++=*s++;
	return p;
}

static H row(H font,int x,int y,int width,W text)
{
	// Topmost, no focus, hidden from the task switcher.
	H w=CreateWindowExW(0x08000088,L"BUTTON",text,0x90000000,
		x,y,width,86,0,0,0,0);
	if (font && w) SendMessageW(w,0x30,(P)font,1);
	return w;
}

static U panel(void *unused)
{
	(void)unused;
	H font=CreateFontW(-32,0,0,0,500,0,0,0,1,0,0,4,0,L"Segoe UI");
	H stats=row(font,40,1820,1000,L"Vince   /   Measuring CPU and memory");
	H gaps=row(font,40,1730,1000,L"Measuring poll intervals");
	H rate=row(font,40,1910,1000,L"Measuring touch");
	H mode=row(font,40,2000,680,L"Touch timing: Adaptive");
	H hide=row(font,724,2000,316,L"Hide stats");
	P oldi=0,oldk=0,oldu=0,last=0;
	U hidden=0;
	Message msg;
	QueryPerformanceCounter(&last);
	if (!SetTimer(0,0,1000,0)) return 1;
	while (GetMessageW(&msg,0,0,0)>0) {
		DispatchMessageW(&msg);
		if (msg.id==0x202 && msg.hwnd==mode) { // WM_LBUTTONUP
			U next=!__atomic_load_n(&adaptive,__ATOMIC_RELAXED);
			__atomic_store_n(&adaptive,next,__ATOMIC_RELAXED);
			SetWindowTextW(mode,next ? L"Touch timing: Adaptive" : L"Touch timing: v25 fixed");
		}
		if (msg.id==0x202 && msg.hwnd==hide) {
			hidden=!hidden;
			ShowWindow(stats,hidden ? 0 : 4);
			ShowWindow(gaps,hidden ? 0 : 4);
			ShowWindow(rate,hidden ? 0 : 4);
			ShowWindow(mode,hidden ? 0 : 4);
			SetWindowTextW(hide,hidden ? L"Show stats" : L"Hide stats");
		}
		if (msg.id==0x202 && (msg.hwnd==mode || msg.hwnd==hide)) {
			AcquireSRWLockExclusive(&lock);
			reset_window(&window,0);
			QueryPerformanceCounter(&last);
			ReleaseSRWLockExclusive(&lock);
			oldk=0;
			SetWindowTextW(gaps,L"Measuring poll intervals");
			SetWindowTextW(rate,L"Measuring touch");
			continue;
		}
		if (msg.id!=0x113 || hidden) continue; // WM_TIMER
		unsigned short buf[192],*p=buf;
		P i,k,u,now;
		Memory mem;
		mem.length=sizeof(mem);
		p=number(p,GetActiveProcessorCount(0xffff));
		p=label(p,L" active CPUs     ");
		if (GetSystemTimes(&i,&k,&u)) {
			P total=k-oldk+u-oldu;
			if (oldk && total && total>=i-oldi) {
				p=number(p,100*(total-(i-oldi))/total);
				p=label(p,L"% busy     ");
			}
			oldi=i; oldk=k; oldu=u;
		}
		if (GlobalMemoryStatusEx(&mem)) {
			p=number(p,mem.available>>20);
			p=label(p,L" / ");
			p=number(p,mem.total>>20);
			p=label(p,L" MiB available / total");
		}
		*p=0;
		SetWindowTextW(stats,buf);
		AcquireSRWLockExclusive(&lock);
		QueryPerformanceCounter(&now);
		Timing t=window;
		reset_window(&window,1);
		ReleaseSRWLockExclusive(&lock);
		if (frequency && t.gaps) {
			P mean=t.intervals*10000/frequency/t.gaps;
			p=label(buf,L"Poll interval     ");
			p=number(p,mean/10);
			*p++='.';
			p=number(p,mean%10);
			p=label(p,L" ms mean     ");
			p=number(p,(t.longest*1000+frequency/2)/frequency);
			p=label(p,L" ms max");
			*p=0;
			SetWindowTextW(gaps,buf);
		} else SetWindowTextW(gaps,L"Waiting for two polls");
		if (frequency && now>last && t.samples) {
			p=number(buf,t.samples*frequency/(now-last));
			p=label(p,L" polls/s     ");
			p=number(p,t.cost*1000000/frequency/t.samples);
			p=label(p,L" us/poll     ");
			p=number(p,t.cost*1000/(now-last));
			p=label(p,L" ms/s in firmware calls");
			*p=0;
			SetWindowTextW(rate,buf);
		} else SetWindowTextW(rate,L"No samples");
		last=now;
	}
	return 0;
}
