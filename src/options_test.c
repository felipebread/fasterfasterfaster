/* Compile real production handlers with deterministic Win32 stand-ins.
 * Does not start a game or issue any real controller / timing requests. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static DWORD tid=21, frontId=21, now=0, sleepArg, sleepCalls;
static BOOL minimized=FALSE;
static HWND mockFront=(HWND)(uintptr_t)1;
static DWORD padCalls, padIndex, padStatus;
static unsigned checks;

static DWORD WINAPI fakeXI(DWORD i, XINPUT_STATE *s) {
    ++padCalls; padIndex=i;
    if(s && padStatus==ERROR_SUCCESS) s->dwPacketNumber=padCalls;
    return padStatus;
}
#define GetCurrentThreadId() tid
#define GetForegroundWindow() mockFront
#define GetWindowThreadProcessId(w,pid) frontId
#define IsIconic(w) minimized
#define Sleep(n) do { sleepArg=(n); ++sleepCalls; } while(0)
#define GetTickCount() now
#include "frame_options.h"

#define CHECK(cond) do { ++checks; if(!(cond)) {fprintf(stderr,"FAIL at line %d: %s\n",__LINE__,#cond); return 1;} } while(0)
#define VERIFY_WAIT(ms,site,action,expected) do { DWORD calls=sleepCalls; \
    CHECK(frameWait((ms),(site))==(action)); CHECK(sleepCalls==calls+1 && sleepArg==(expected)); } while(0)
int main(void) {
    mainTid=21; fasterWait=1;
    VERIFY_WAIT(1,FRAME_YIELD_RETURN,1,0);
    VERIFY_WAIT(1,FRAME_YIELD_RETURN+1,0,1);
    VERIFY_WAIT(0,FRAME_YIELD_RETURN,0,0);
    VERIFY_WAIT(12,FRAME_YIELD_RETURN,0,12);
    VERIFY_WAIT(INFINITE,FRAME_YIELD_RETURN,0,INFINITE);
    tid=22; VERIFY_WAIT(1,FRAME_YIELD_RETURN,0,1); tid=21;
    frontId=23; VERIFY_WAIT(1,FRAME_YIELD_RETURN,0,1); frontId=21;
    minimized=TRUE; VERIFY_WAIT(1,FRAME_YIELD_RETURN,0,1); minimized=FALSE;
    mockFront=NULL; VERIFY_WAIT(1,FRAME_YIELD_RETURN,0,1); mockFront=(HWND)(uintptr_t)1;
    fasterWait=0; VERIFY_WAIT(1,FRAME_YIELD_RETURN,0,1);
    fasterWait=1; VERIFY_WAIT(1,FRAME_YIELD_RETURN,1,0);
    realXI=fakeXI; padRetryMs=100;
    XINPUT_STATE state={0};
    padStatus=ERROR_DEVICE_NOT_CONNECTED;
    now=1000;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==1 && padIndex==0);
    now=1099;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==1);
    CHECK(poll(1,&state,POLL_RETURN)==padStatus && padCalls==2 && padIndex==1);
    CHECK(poll(0,&state,POLL_RETURN+1)==padStatus && padCalls==3);
    tid=23;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==4); tid=21;
    CHECK(poll(0,NULL,POLL_RETURN)==padStatus && padCalls==5);
    CHECK(poll(XUSER_MAX_COUNT,&state,POLL_RETURN)==padStatus && padCalls==6);
    padStatus=ERROR_SUCCESS;
    now=1100;
    CHECK(poll(0,&state,POLL_RETURN)==ERROR_SUCCESS && padCalls==7 && state.dwPacketNumber==7);
    CHECK(poll(0,&state,POLL_RETURN)==ERROR_SUCCESS && padCalls==8 && state.dwPacketNumber==8);
    CHECK(poll(1,&state,POLL_RETURN)==ERROR_DEVICE_NOT_CONNECTED && padCalls==8 && state.dwPacketNumber==8);
    padStatus=ERROR_BAD_ARGUMENTS;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==9);
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==10);
    padStatus=ERROR_DEVICE_NOT_CONNECTED;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==11);
    padRetryMs=0;
    CHECK(poll(0,&state,POLL_RETURN)==padStatus && padCalls==12);
    padRetryMs=100;
    now=0xfffffff0u;
    CHECK(poll(2,&state,POLL_RETURN)==padStatus && padCalls==13);
    now=83;
    CHECK(poll(2,&state,POLL_RETURN)==padStatus && padCalls==13);
    now=84;
    CHECK(poll(2,&state,POLL_RETURN)==padStatus && padCalls==14);
    puts("Production handler checks passed.");
    printf("%u assertions, x86, simulated Win32/XInput calls.\n",checks);
    return 0;
}
