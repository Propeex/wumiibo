#pragma once
#include "ui.hpp"
#include "States/Initial.hpp"
#include "States/MainMenu.hpp"
#include "States/Download.hpp"
#include "States/GameSelection.hpp"
#include "States/AmiiboSelection.hpp"
#include "States/Toggle.hpp"
#include "States/RegistryCheck.hpp"
#include "Utils/TitleManager.hpp"
#include "Utils/JsonManager.hpp"
#include "Utils/DownloadManager.hpp"
#include "Utils/AutoRegister.hpp"

#ifndef APP_VERSION
#define APP_VERSION "dev-build"
#endif

class App{
    public:
        void Intialize(bool recovery=false);
        bool IsRecovery() const{return m_recovery;}
        bool IsDatabaseUpdate() const{return m_databaseUpdate;}
        void SetDatabaseUpdate(bool value){m_databaseUpdate=value;}
        void RunLoop();
        void Finalize();
        void ChangeState(auto newstate);
        auto& GetTitleManager(){ return m_titlemanager; };
        auto& GetJsonManager(){ return m_jsonmanager; };
        auto& GetDownloadManager(){ return m_downloadmanager; };
        void SetTitle(uint64_t tid) { m_currenttitle = tid; };
        uint64_t GetTitle() { return m_currenttitle; };
        bool IsConnected() { return m_connected; };
        bool IsReboot() { return m_reboot; };
        void SetRegistration(uint64_t tid, const Utils::RegistryResult& result) { m_registry[tid] = result; }
        const Utils::RegistryResult& GetRegistration(uint64_t tid) const {
            static const Utils::RegistryResult empty{};
            auto it = m_registry.find(tid);
            return it != m_registry.end() ? it->second : empty;
        }
    private:
        Initial m_initial;
        MainMenu m_mainmenu;
        Download m_download;
        GameSelection m_gameselection;
        AmiiboSelection m_amiiboselection;
        Toggle m_toggle;
        RegistryCheck m_registrycheck;
        ui::State *m_currstate = nullptr;
        Utils::TitleManager m_titlemanager;
        Utils::JsonManager m_jsonmanager;
        Utils::DownloadManager m_downloadmanager;

        std::map<uint64_t, Utils::RegistryResult> m_registry;
        uint64_t m_currenttitle = 0;
        bool m_recovery=false,m_databaseUpdate=false;
        bool m_connected = false;
        bool m_reboot = false;
};
