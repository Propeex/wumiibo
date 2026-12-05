#pragma once
#include <3ds.h>
#include "DirectoryLister.h"
#include "AmiiboFile.h"
#include "TagState.h"
#include "Configuration.h"
#include "ScanLifecycle.h"
extern "C"
{
    #include "input.h"
    #include "draw.h"
    #include "mythread.h"
}
class NFC
{
    public:
        NFC(){LightLock_Init(&m_tagLock);}
        void ReadConfiguration();
        void LockTag(){LightLock_Lock(&m_tagLock);}
        void UnlockTag(){LightLock_Unlock(&m_tagLock);}
        void EndScan(int state);
        void BeginScan();
        void NotifyTag();
        void MarkSelected(const char* path);
        const char* GetActivePath() const{return m_activePath;}
        bool Presented() const{return m_scan.Presented();}
        void CreateHidThread();
        void FreeUpThreads();
        static void StartMenu();
        static void FinishMenu();
        static void DisplayError(const char *str);
        DirectoryLister *GetDirectory(){
            return &m_directory;
        }
        AmiiboFile *GetAmiibo(){
            return &m_amiibo;
        }
        int GetTagState(bool skip = true){
            return m_state.Get(skip);
        }
        void SetTagState(int state){
            m_state = state;
        }
        Handle *GetInRangeEvent(){
            return &m_taginrange;
        }
        Handle *GetOutOfRangeEvent(){
            return &m_tagoutofrange;
        }
        void UpdateLastCommandTime(u64 time){
            m_lastcommandtime = time;
        }
        u64 GetLastCommandTime(){
            return m_lastcommandtime;
        }
        u32 GetMenuCombo(){
            u32 val = m_config.GetMenuCombo();
            return val;
        }
        void UpdateSignal(u32 val){
            m_wassignalled = val;
        }
        u32 GetSignal(){
            return m_wassignalled;
        }
        
        int m_selected = 0;
        s32 m_menurefcount = 0;
        MyThread m_eventthread;
    private:
        MyThread m_hidthread;
        uint8_t m_hidthreadcreated = 0;
        uint8_t m_wassignalled = 0;
        DirectoryLister m_directory;
        AmiiboFile m_amiibo;
        TagState m_state;
        Handle m_taginrange;
        Handle m_tagoutofrange;
        u64 m_lastcommandtime=0;
        LightLock m_tagLock;
        ScanLifecycle m_scan;
        char m_activePath[WUMIIBO_PATH_BYTES]{};
        Configuration m_config;
};
// Keep tag data, event transitions and the active write path consistent.
class NfcTagGuard {
public:
    explicit NfcTagGuard(NFC& nfc):nfc(nfc){nfc.LockTag();}
    ~NfcTagGuard(){nfc.UnlockTag();}
    NfcTagGuard(const NfcTagGuard&)=delete;
private:
    NFC& nfc;
};
