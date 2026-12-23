/* Return addresses relative to the game image base. */
#define FRAME_YIELD_RETURN 0x0018c53fu
#define POLL_RETURN        0x001a105au
#define RETURN_RVA ((uintptr_t)__builtin_return_address(0)-(uintptr_t)game)
static DWORD mainTid;
static int fasterWait;
static DWORD padRetryMs;
static DWORD (WINAPI *realXI)(DWORD,XINPUT_STATE*);
typedef struct { DWORD when; BOOL empty; } Pad;
static Pad pads[XUSER_MAX_COUNT];

static int frameWait(DWORD ms,uintptr_t caller) {
    if(ms==1 && caller==FRAME_YIELD_RETURN && GetCurrentThreadId()==mainTid && fasterWait) {
        HWND front=GetForegroundWindow();
        if(front && GetWindowThreadProcessId(front,NULL)==mainTid && !IsIconic(front)) {
            Sleep(0);
            return 1;
        }
    }
    Sleep(ms);
    return 0;
}

static DWORD poll(DWORD i,XINPUT_STATE *out,uintptr_t caller) {
    if(caller!=POLL_RETURN || !out || i>=XUSER_MAX_COUNT || GetCurrentThreadId()!=mainTid || !padRetryMs)
        return realXI(i,out);
    /* A successful call is never cached. DWORD subtraction works across wrap. */
    Pad *p=pads+i;
    if(p->empty && (DWORD)(GetTickCount()-p->when)<padRetryMs) return ERROR_DEVICE_NOT_CONNECTED;
    DWORD rc=realXI(i,out);
    p->empty=rc==ERROR_DEVICE_NOT_CONNECTED;
    if(p->empty) p->when=GetTickCount();
    return rc;
}
