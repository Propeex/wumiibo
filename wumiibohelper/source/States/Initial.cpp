#include "Initial.hpp"
#include "../app.hpp"
#include "../Utils/Misc.hpp"

Initial::Initial(){
    LightLock_Init(&m_lock);
}

Initial::~Initial(){
}

void Initial::OnStateEnter(App *app){
    m_textbuf = C2D_TextBufNew(1000);
    m_renderedMessage.clear();
    std::string str = "초기화 중";
    SetString(str);
    m_broken = false;
    m_cancel.store(false);
    const bool started = worker.CreateThread([](Initial& initial, App *app) -> void{
        auto& jsonmanager = app->GetJsonManager();
        auto& titlemanager = app->GetTitleManager();
        // Beta: use bundled or user-supplied validated data. Never overwrite local
        // Korean compatibility files with the upstream English database at startup.
        std::string str = "데이터 불러오는 중";
        initial.SetString(str);
        jsonmanager.ReadAmiibosJson();
        jsonmanager.ReadGamesIDJson();
        titlemanager.PopulateTitleList();
        auto titles = titlemanager.GetTitleList();
        auto titlelistsize = titlemanager.GetSize();
        jsonmanager.PopulateAmiiboMap(titles, titlelistsize);
        auto filteredtitles = jsonmanager.GetCompatibleTitles();
        auto filteredtitlescount = jsonmanager.GetCompatibleTitlesCount();
        str = "찾은 게임: " + std::to_string(filteredtitlescount);
        initial.SetString(str);
        if (initial.m_cancel.load()) return;
        titlemanager.PopulateIcons(filteredtitles, filteredtitlescount);
        for (size_t idx = 0; idx < filteredtitlescount; ++idx) {
            if (initial.m_cancel.load()) break;
            auto tid = filteredtitles[idx];
            const auto& name = titlemanager.GetTitleDescription()[idx];
            initial.SetString("아미보 자동 등록 중\n" + name + "\n" + std::to_string(idx + 1) + "/" + std::to_string(filteredtitlescount));
            const auto result = Utils::RegisterGameAmiibos("/wumiibo", tid, jsonmanager.GetAmiibosForTitles(tid),
                [&initial] { return initial.m_cancel.load(); });
            app->SetRegistration(tid, result);
        }
    }, *this, app);
    if (!started) {
        m_broken = true;
        SetString("게임 검색 시작 실패. START: 종료");
    }
}

void Initial::OnStateExit(App *app){
    m_cancel.store(true);
    worker.Join();
    (void)app;
    C2D_TextBufDelete(m_textbuf);
}

std::optional<ui::States> Initial::HandleEvent(){
    if(worker.IsDone() && !m_broken)
        return ui::States::MainMenu;
    return {};
}

void Initial::RenderLoop(){
    auto top = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Top);
    auto bottom = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Bottom);

    /* Top */
    C2D_SceneBegin(top);
    C2D_TargetClear(top, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Top);
    ui::Elements::Icon::GetInstance().DrawIconInMiddle(ui::Screen::Top, true);

    /* Bottom */
    C2D_SceneBegin(bottom);
    C2D_TargetClear(bottom, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Bottom);
    LightLock_Lock(&m_lock);
    if (m_renderedMessage != m_message) {
        C2D_TextBufClear(m_textbuf);
        m_renderedMessage = m_message;
        ui::ParseText(&m_text, m_textbuf, m_renderedMessage.c_str());
        C2D_TextOptimize(&m_text);
    }
    float height = 0, width = 0;
    C2D_TextGetDimensions(&m_text, 0.5f, 0.5f, &width, &height);
    auto y = (ui::Dimensions::GetHeight() - height) / 2;
    C2D_DrawText(&m_text, C2D_AlignCenter, 160.0f, y, 1.0f, 0.5f, 0.5f);
    LightLock_Unlock(&m_lock);
}

void Initial::SetString(const std::string &str){
    LightLock_Lock(&m_lock);
    m_message = str;
    // Only the render thread parses GPU text.
    LightLock_Unlock(&m_lock);
}