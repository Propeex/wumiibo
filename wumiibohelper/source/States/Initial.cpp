#include "Initial.hpp"
#include "../app.hpp"
#include "../Utils/Misc.hpp"
#include "../Utils/UpdateManager.hpp"
#include "../Utils/ImageCache.hpp"

Initial::Initial(){
    LightLock_Init(&m_lock);
}

Initial::~Initial(){
}

void Initial::OnStateEnter(App *app){
    m_textbuf = C2D_TextBufNew(1000);
    m_progress.Begin();
    std::string str = "초기화 중";
    SetString(str);
    m_broken = false;
    m_cancel.store(false);
    const bool started = worker.CreateThread([](Initial& initial, App *app) -> void{
        Utils::Images::Sync([&initial]{return initial.m_cancel.load();},[&initial](const std::string& s){initial.SetString(s);},false);
        if(initial.m_cancel.load())return;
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
        titlemanager.PopulateIcons(filteredtitles, filteredtitlescount, jsonmanager.GetKoreanTitles());
        size_t all = 0, completed = 0;
        for (size_t i = 0; i < filteredtitlescount; ++i)
            all += Utils::CountRegistryItems(jsonmanager.GetAmiibosForTitles(filteredtitles[i]));
        for (size_t idx = 0; idx < filteredtitlescount; ++idx) {
            if (initial.m_cancel.load()) break;
            auto tid = filteredtitles[idx];
            const auto& name = titlemanager.GetTitleDescription()[idx];
            initial.m_progress.SetGame(name, idx+1, filteredtitlescount, completed, all);
            const auto result = Utils::RegisterGameAmiibos("/wumiibo", tid, jsonmanager.GetAmiibosForTitles(tid),
                [&initial] { return initial.m_cancel.load(); },
                [&initial](Utils::RegistryPhase phase, const Utils::RegistryResult& r) { initial.m_progress.Publish(phase, r); });
            app->SetRegistration(tid, result);
            completed += std::min(result.required, result.existing + result.created + result.failed);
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
    if(worker.IsDone() && !m_broken){
        worker.Join();
        Utils::Updates::ConfirmProgramBoot();
        return ui::States::MainMenu;
    }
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
    m_progress.Render(m_textbuf, m_text);
}

void Initial::SetString(const std::string &str){
    m_progress.Message(str);
}