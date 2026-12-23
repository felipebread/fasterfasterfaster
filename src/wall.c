#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <xinput.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
#include <stdarg.h>

_Static_assert(sizeof(void*) == 4, "WALL-E is a 32-bit game");
static WCHAR gamePath[MAX_PATH], folder[MAX_PATH], ini[MAX_PATH];
static BYTE *game;
static LONG initialized;
static FILE *logfile;
static void note(const char *fmt, ...) {
    if (!logfile) return;
    va_list v; va_start(v,fmt); vfprintf(logfile,fmt,v); va_end(v);
    fputc('\n',logfile); fflush(logfile);
}
static int opt(const wchar_t *key,int d) {
    return GetPrivateProfileIntW(L"FasterFasterFaster",key,d,ini);
}
static BOOL same_build(void) {
    static const BYTE expected[32] = {
        0x35,0x31,0x54,0xf4,0xa6,0x0b,0xb7,0x2d,0x44,0x3d,0xce,0x8d,0x81,0x20,0x58,0x55,
        0x2c,0x8f,0xbc,0x09,0xc5,0xd3,0xec,0xe6,0x10,0xdc,0xc7,0xd3,0x75,0x19,0xea,0xde };
    DWORD size = GetModuleFileNameW(NULL,gamePath,MAX_PATH);
    if (!size || size >= MAX_PATH-40) return FALSE;
    wcscpy(folder,gamePath);
    WCHAR *name = wcsrchr(folder,L'\\');
    if (!name || _wcsicmp(name+1,L"WALL-E.exe")) return FALSE;
    name[1]=0;
    wcscpy(ini,folder); wcscat(ini,L"FasterFasterFaster.ini");
    HANDLE file=CreateFileW(gamePath,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok=FALSE;
    BCRYPT_ALG_HANDLE alg=NULL; BCRYPT_HASH_HANDLE hash=NULL;
    BYTE data[16384], digest[32]; DWORD n=0, read=0;
    if(GetFileSize(file,NULL)!=5895696 || BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 ||
       BCryptCreateHash(alg,&hash,NULL,0,NULL,0,0)<0) goto done;
    while(ReadFile(file,data,sizeof(data),&n,NULL) && n) {
        if(BCryptHashData(hash,data,n,0)<0) goto done;
        read+=n;
    }
    ok=read==5895696 && BCryptFinishHash(hash,digest,sizeof(digest),0)>=0 && !memcmp(expected,digest,sizeof(digest));
done:
    if(hash) BCryptDestroyHash(hash);
    if(alg) BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(file);
    return ok;
}

#include "frame_options.h"

static void WINAPI gameWait(DWORD ms) { frameWait(ms,RETURN_RVA); }
static DWORD WINAPI gamePad(DWORD i,XINPUT_STATE *out) { return poll(i,out,RETURN_RVA); }

static void start_game_options(void) {
    /* Only the two verified, non-executable import slots in WALL-E.exe.
     * If another mod has already changed one, leave it alone. */
    void **sleepSlot=(void**)(game+0x003b31b4), **padSlot=(void**)(game+0x003b3438);
    DWORD old=0,unused=0;
    BOOL wantSleep=fasterWait!=0, wantPad=padRetryMs>0;
    void *waitHandler=(void*)gameWait, *padHandler=(void*)gamePad;
    if(wantSleep && *sleepSlot==(void*)Sleep && VirtualProtect(sleepSlot,4,PAGE_READWRITE,&old)) {
        void *prior=InterlockedCompareExchangePointer(sleepSlot,waitHandler,(void*)Sleep);
        VirtualProtect(sleepSlot,4,old,&unused);
        note("Frame wait %s",prior==(void*)Sleep?"ready":"skipped (conflict)");
    } else if(wantSleep) note("Frame wait unavailable");
    if(wantPad && realXI && *padSlot==(void*)realXI && VirtualProtect(padSlot,4,PAGE_READWRITE,&old)) {
        void *prior=InterlockedCompareExchangePointer(padSlot,padHandler,(void*)realXI);
        VirtualProtect(padSlot,4,old,&unused);
        note("Empty controller check %s",prior==(void*)realXI?"ready":"skipped (conflict)");
    } else if(wantPad) note("Empty controller check unavailable");
}

__declspec(dllexport) void __cdecl InitializeASI(void) {
    if(InterlockedExchange(&initialized,1)) return;
    game=(BYTE *)GetModuleHandleW(NULL);
    if(!game || !same_build()) return;
    mainTid=GetCurrentThreadId();
    WCHAR path[MAX_PATH]; wcscpy(path,folder); wcscat(path,L"FasterFasterFaster.log");
    logfile=_wfopen(path,L"w");
    if(opt(L"Enabled",1)!=1) {
        note("WALL-E build verified. Disabled in FasterFasterFaster.ini.");
        if(logfile) {fclose(logfile); logfile=NULL;}
        return;
    }
    fasterWait=opt(L"FrameYield",1);
    if(fasterWait!=1) fasterWait=0;
    padRetryMs=(DWORD)opt(L"EmptyPadRetryMs",0);
    if(padRetryMs>1000) padRetryMs=0;
    HMODULE xi=GetModuleHandleW(L"xinput1_3.dll");
    realXI=xi?(void*)GetProcAddress(xi,"XInputGetState"):NULL;
    note("WALL-E 1.0.0.1 verified. x86, pid=%lu, tid=%lu, frame yield=%d, empty pad retry=%lums",
         GetCurrentProcessId(),mainTid,fasterWait,padRetryMs);
    start_game_options();
    if(!fasterWait) note("Original frame wait selected");
    if(!padRetryMs) note("Original controller polling selected");
    if(logfile) {fclose(logfile); logfile=NULL;}
}
