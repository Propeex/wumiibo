#pragma once
#include "../ui.hpp"
#include "../workerthread.hpp"
#include <atomic>
#include <string>
class Download : public ui::State {
public:
    Download(){LightLock_Init(&m_lock);}
    void OnStateEnter(App* app) override;
    void OnStateExit(App* app) override;
    std::optional<ui::States> HandleEvent() override;
    void RenderLoop() override;
    void SetString(const std::string& str);
    bool BlocksExit() const{return m_running&&m_installing;}
    bool ExitRequested() const{return m_exitRequested;}
private:
    bool m_recovery=false,m_database=false,m_images=false,m_running=false,m_attempted=false;
    bool m_installing=false,m_ready=false,m_exitRequested=false,m_applied=false;
    std::atomic<bool> m_cancel{false};
    LightLock m_lock;
    std::string m_message,m_rendered;
    C2D_TextBuf m_buf=nullptr;
    C2D_Text m_text{};
    WorkerThread<Download&> worker;
};
