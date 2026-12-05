#include "RegistryCheck.hpp"
#include "../app.hpp"

void RegistryCheck::OnStateEnter(App* app) {
    m_app = app; m_title = app->GetTitle();
    m_buf = C2D_TextBufNew(1500);
    m_progress.Begin();
    Start(false);
}
void RegistryCheck::Start(bool repair) {
    m_repair = repair; m_canRepair = false; m_cancel.store(false);
    m_progress.Begin();
    m_progress.Message(repair ? "누락 아미보 복구 중" : "아미보 파일 검사 중");
    m_running = worker.CreateThread([](RegistryCheck& self) {
        const auto& items = self.m_app->GetJsonManager().GetAmiibosForTitles(self.m_title);
        self.m_progress.SetGame(self.m_repair ? "누락 아미보 복구" : "아미보 파일 검사", 1, 1, 0, Utils::CountRegistryItems(items));
        auto cancel = [&self] { return self.m_cancel.load(); };
        auto progress = [&self](Utils::RegistryPhase p, const Utils::RegistryResult& r) { self.m_progress.Publish(p,r); };
        if (self.m_repair)
            self.m_result = Utils::RegisterGameAmiibos("/wumiibo", self.m_title, items, cancel, progress, true);
        else
            self.m_result = Utils::InspectGameAmiibos("/wumiibo", self.m_title, items, cancel, progress);
    }, *this);
    if (!m_running) m_progress.Message("작업 시작 실패\nB: 돌아가기");
}
std::optional<ui::States> RegistryCheck::HandleEvent() {
    if (m_running && worker.IsDone()) {
        worker.Join(); m_running = false;
        const auto& r = m_result;
        if (r.cancelled || r.failed) {
            m_progress.Message("검사 또는 복구 실패\n기존 파일은 삭제하지 않았습니다.\nB: 돌아가기");
        } else if (m_repair) {
            m_app->SetRegistration(m_title, r);
            m_progress.Message("복구 완료: " + std::to_string(r.created) + "개\n기존 파일 유지: " +
                               std::to_string(r.existing) + "개\n비정상 형식 파일 유지: " +
                               std::to_string(r.malformed) + "개\nB: 돌아가기");
        } else {
            m_canRepair = r.missing > 0;
            m_progress.Message("검사 완료\n호환 " + std::to_string(r.required) + "개 / 정상 " +
                               std::to_string(r.existing) + "개\n누락 " + std::to_string(r.missing) +
                               "개 / 비정상 형식 " + std::to_string(r.malformed) +
                               "개\n" + (m_canRepair ? "A: 누락 복구  B: 돌아가기" : "B: 돌아가기"));
        }
    }
    const u32 keys = hidKeysDown();
    if (keys & KEY_B) return ui::GameSelection;
    if (!m_running && m_canRepair && (keys & KEY_A)) Start(true);
    return {};
}
void RegistryCheck::OnStateExit(App*) {
    m_cancel.store(true); worker.Join(); m_running = false;
    C2D_TextBufDelete(m_buf); m_buf = nullptr;
}
void RegistryCheck::RenderLoop() {
    auto top = ui::g_RenderTarget.GetRenderTarget(ui::Top);
    auto bottom = ui::g_RenderTarget.GetRenderTarget(ui::Bottom);
    C2D_SceneBegin(top); C2D_TargetClear(top, C2D_Color32(236,240,241,255));
    ui::Elements::DrawBars(ui::Top); ui::Elements::Icon::GetInstance().DrawIconInMiddle(ui::Top);
    C2D_SceneBegin(bottom); C2D_TargetClear(bottom, C2D_Color32(236,240,241,255));
    ui::Elements::DrawBars(ui::Bottom);
    m_progress.Render(m_buf, m_text);
}
