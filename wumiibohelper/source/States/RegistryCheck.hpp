#pragma once
#include "../ui.hpp"
#include "../workerthread.hpp"
#include "RegistryProgressView.hpp"
class RegistryCheck : public ui::State {
public:
    void OnStateEnter(App* app) override;
    void OnStateExit(App* app) override;
    std::optional<ui::States> HandleEvent() override;
    void RenderLoop() override;
private:
    void Start(bool repair);
    App* m_app = nullptr;
    uint64_t m_title = 0;
    std::atomic<bool> m_cancel{false};
    bool m_running = false, m_repair = false, m_canRepair = false;
    Utils::RegistryResult m_result{};
    RegistryProgressView m_progress;
    WorkerThread<RegistryCheck&> worker;
    C2D_TextBuf m_buf = nullptr;
    C2D_Text m_text{};
};
