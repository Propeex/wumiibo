#include "nfc.h"
#include <cstring>
#include <cstdlib>
extern "C" {
#include "logger.h"
#include "memory.h"
#include "pmdbgext.h"
}

static constexpr u32 WORKER_STACK_SIZE = 0x2000;

extern "C"
{
    bool hidShouldUseIrrst(void) {
        return false;
    }
}

static u64 GetCurrentGame()
{
    pmDbgInit();
    FS_ProgramInfo programInfo;
    u64 tid;
    u32 launchFlags;
    u32 pid;
    Result res = PMDBG_GetCurrentAppInfo(&programInfo, &pid, &launchFlags);
    pmDbgExit();
    if (R_FAILED(res))
        return -1;
    return programInfo.programId;
}

// Called only while the tag lock is held.
void NFC::EndScan(int state){
    m_amiibo.Reset();
    m_scan.End();
    m_activePath[0]=0;
    m_wassignalled=0;
    m_lastcommandtime=osGetTime();
    svcClearEvent(m_taginrange);
    svcClearEvent(m_tagoutofrange);
    SetTagState(state);
}
void NFC::BeginScan(){
    if(m_scan.NeedsResetOnStart())EndScan(TagStates::Scanning);
    else{
        svcClearEvent(m_taginrange);
        svcClearEvent(m_tagoutofrange);
        SetTagState(TagStates::Scanning);
    }
    NotifyTag();
}
void NFC::NotifyTag(){
    if(GetTagState()!=TagStates::Scanning||!m_amiibo.HasParsed())return;
    if(m_scan.Announce()){
        m_wassignalled=1;
        m_lastcommandtime=osGetTime();
        SetTagState(TagStates::InRange);
        svcClearEvent(m_tagoutofrange);
        svcSignalEvent(m_taginrange);
    }
}
void NFC::MarkSelected(const char* path){
    strncpy(m_activePath,path,sizeof(m_activePath)-1);
    m_activePath[sizeof(m_activePath)-1]=0;
    m_scan.Select();
    m_lastcommandtime=osGetTime();
    m_wassignalled=0;
    // Selection while waiting for a fresh tag may follow an out-of-range
    // notification from the prior scan.
    if(GetTagState()==TagStates::OutOfRange)SetTagState(TagStates::Scanning);
    NotifyTag();
}
void EventThread(void *arg){
    NFC* nfc=(NFC*)arg;
    while(true){
        svcSleepThread(100000000LL);
        NfcTagGuard lock(*nfc);
        nfc->NotifyTag();
        // Preserve mounted data for writes until an explicit scan/session end.
        // The old thread repeatedly signalled and even consumed the game's
        // in-range event itself. No re-announcement of a consumed selection.
        int state=nfc->GetTagState();
        if(nfc->Presented()&&(state==TagStates::InRange||state==TagStates::DataReady||state==TagStates::IdentificationDataReady)
            && osGetTime()-nfc->GetLastCommandTime()>4000){
            nfc->SetTagState(TagStates::OutOfRange);
            svcClearEvent(*nfc->GetInRangeEvent());
            svcSignalEvent(*nfc->GetOutOfRangeEvent());
        }
    }
}
void hidThread(void *arg){
    NFC* nfc=(NFC*)arg;
    while(true){
        svcSleepThread(100000000LL);
        hidScanInput();
        const u32 combo=nfc->GetMenuCombo();
        if((hidKeysHeld()&combo)!=combo)continue;
        nfc->StartMenu();
        char folder[30]{},stid[17]{};
        strcpy(folder,"/wumiibo/");
        const u64 tid=GetCurrentGame();
        hexItoa(tid,stid,16,true);
        strcat(folder,stid);
        auto* dir=nfc->GetDirectory();
        dir->SetGameRoot(folder);
        if(R_FAILED(dir->PopulateEntries(folder))){
            dir->SetGameRoot("/wumiibo");
            dir->PopulateEntries("/wumiibo");
        }
        const char* error=nullptr;
        if(dir->ListEntries()>=0&&dir->ConstructFileLocation()){
            const char* path=dir->GetSelectedFileLocation();
            {
                NfcTagGuard lock(*nfc);
                // Never let file navigation replace the previous active write path.
                int state=nfc->GetTagState();
                const bool scanning=state==TagStates::Scanning||state==TagStates::InRange||
                    state==TagStates::DataReady||state==TagStates::IdentificationDataReady||state==TagStates::OutOfRange;
                nfc->EndScan(scanning?TagStates::Scanning:state);
                auto* amiibo=nfc->GetAmiibo();
                Result ret=amiibo->ReadDecryptedFile(path);
                if(R_FAILED(ret))error="파일을 열 수 없습니다.";
                else{
                    ret=amiibo->ParseDecryptedFile();
                    if(ret==-1)error="암호화된 파일입니다.";
                    else if(ret<0)error="파일을 읽을 수 없습니다.";
                    else if(ret==1){
                        amiibo->SaveDecryptedFile();
                        if(R_FAILED(amiibo->WriteDecryptedFile(path)))error="UID 저장 실패";
                    }
                }
                if(!error)nfc->MarkSelected(path);
                else amiibo->Reset();
            }
            if(error)nfc->DisplayError(error);
        }
        nfc->FinishMenu();
        // Holding the invocation combo must not immediately reopen the menu.
        while((getKeysPressed()&combo)==combo)svcSleepThread(10000000LL);
    }
}
void NFC::DisplayError(const char *str)
{
    Draw_ClearFramebuffer();
    Draw_DrawString(5, 3, COLOR_TITLE, "워미보 메뉴");
    Draw_DrawString(15, 24, COLOR_WHITE, str);
    Draw_FlushFramebuffer();
    u32 key = waitInput();
}

void NFC::StartMenu()
{
    Draw_Lock();
    svcKernelSetState(0x10000, 1 | 2);
    svcSleepThread(5 * 1000 * 100LL);
    Draw_AllocateFramebufferCache(FB_BOTTOM_SIZE);
    Draw_SetupFramebuffer();
    Draw_ClearFramebuffer();
}

void NFC::FinishMenu()
{
    Draw_FlushFramebuffer();
    Draw_RestoreFramebuffer();
    svcKernelSetState(0x10000, 1 | 2);
    svcSleepThread(5 * 1000 * 100LL);
    Draw_FreeFramebufferCache();
    Draw_Unlock();
}

void NFC::CreateHidThread()
{
    hidSetRepeatParameters(200, 100);
    if(!m_hidthreadcreated)
    {
        svcCreateEvent(&m_taginrange, RESET_ONESHOT);
        svcCreateEvent(&m_tagoutofrange, RESET_ONESHOT);
        // m_selected = 1;
        MyThread_Create(&m_hidthread, hidThread, this, NULL, WORKER_STACK_SIZE, 47, -2);
        MyThread_Create(&m_eventthread, EventThread, this, NULL, WORKER_STACK_SIZE, 47, -2);
        m_hidthreadcreated = 1;
    }
}

void NFC::FreeUpThreads()
{
    svcCloseHandle(m_taginrange);
    svcCloseHandle(m_tagoutofrange);
    MyThread_Join(&m_hidthread, 1e+9);
    MyThread_Join(&m_eventthread, 1e+9);
}

void NFC::ReadConfiguration()
{
    //char *name = "/settings.ini";
    Result ret = m_config.ReadINI("/wumiibo.ini");
    if(ret != 0) return;
    ret = m_config.ParseINI();
    if(ret != 0) return;
}