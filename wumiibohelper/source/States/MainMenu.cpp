#include "MainMenu.hpp"
#include "../app.hpp"

MainMenu::MainMenu(){
    m_selected = 0;

    m_options.push_back("프로그램 업데이트");
    m_options.push_back("게임별 아미보 목록");
    m_options.push_back("워미보 켜기/끄기");
    m_options.push_back("데이터베이스 업데이트");
    m_options.push_back("이미지 관리 (선택)");

    m_descriptions.push_back("GitHub에서 프로그램 업데이트를 확인합니다.");
    m_descriptions.push_back("자동 등록한 게임과 아미보를 확인합니다.");
    m_descriptions.push_back("워미보 기능을 켜거나 끕니다.");
    m_descriptions.push_back("한국어 이름과 호환 게임 DB를 갱신합니다.");
    m_descriptions.push_back("필요할 때만 누락 이미지를 준비합니다.");
}

MainMenu::~MainMenu() {}

void MainMenu::OnStateEnter(App *app){
    m_app=app;
    m_selected = 0;
    m_textbuf = C2D_TextBufNew(1000);
    m_optiontexts.resize(m_options.size());
    m_descriptiontexts.resize(m_descriptions.size());
    for(int i = 0; i < (int)m_options.size(); i++){
        ui::ParseText(&m_optiontexts[i], m_textbuf, m_options[i].c_str());
        C2D_TextOptimize(&m_optiontexts[i]);
    }
    for(int i = 0; i < (int)m_descriptions.size(); i++){
        ui::ParseText(&m_descriptiontexts[i], m_textbuf, m_descriptions[i].c_str());
        C2D_TextOptimize(&m_descriptiontexts[i]);
    }

    std::string versionStr = "v" APP_VERSION;
    ui::ParseText(&m_versiontext, m_textbuf, versionStr.c_str());
    C2D_TextOptimize(&m_versiontext);

}

void MainMenu::OnStateExit(App *app){
    (void)app;
    m_optiontexts.clear();
    m_optiontexts.shrink_to_fit();
    m_descriptiontexts.clear();
    m_descriptiontexts.shrink_to_fit();
    C2D_TextBufDelete(m_textbuf);
}

std::optional<ui::States> MainMenu::HandleEvent(){
    auto kDown = hidKeysDown();
    if(kDown & KEY_DOWN)
        m_selected++;

    if(kDown & KEY_UP)
        m_selected--;

    if(m_selected<0)m_selected=m_options.size()-1;
    else if(m_selected>=(int)m_options.size())m_selected=0;
    if(kDown & KEY_A){
        switch(m_selected){
            case 0:
                m_app->SetImageUpdate(false);
                m_app->SetDatabaseUpdate(false);
                return ui::States::Download;
                break;
            case 1:
                return ui::States::GameSelection;
                break;
            case 2:
                return ui::States::ToggleState;
                break;
            case 3:
                m_app->SetImageUpdate(false);
                m_app->SetDatabaseUpdate(true);
                return ui::States::Download;
            case 4:
                m_app->SetDatabaseUpdate(false);
                m_app->SetImageUpdate(true);
                return ui::States::Download;
        }
    }

    if(m_selected < 0)
        m_selected = m_options.size() - 1;
    else if(m_selected > m_options.size() - 1)
        m_selected = 0;
    return {};
}


void MainMenu::RenderLoop(){
    auto top = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Top);
    auto bottom = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Bottom);

    /* Top */
    C2D_SceneBegin(top);
    C2D_TargetClear(top, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Top);
    ui::Elements::Icon::GetInstance().DrawIconInMiddle(ui::Screen::Top);
    C2D_DrawText(&m_descriptiontexts[m_selected], 0, 10.0f, 210.0f, 1.0f, 0.5f, 0.5f);

    /* Bottom */
    C2D_SceneBegin(bottom);
    C2D_TargetClear(bottom, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Bottom);
    auto y = (ui::Dimensions::GetHeight() - (m_optiontexts.size() * 30.0f)) / 2;
    for(int i = 0; i < (int)m_optiontexts.size(); i++)
    {
        if(i == m_selected)
            C2D_DrawRectSolid (10.0f, y - 5.0f, 0.5f, ui::Dimensions::GetWidth(ui::Screen::Bottom) - 20.0f, 30.0f, 0x50227ee6);
        C2D_DrawText(&m_optiontexts[i], C2D_AlignCenter, 160.0f, y, 1.0f, 0.5f, 0.5f);
        y += 30.0f;
    }
    // Draw version string in top-right corner
    float textWidth, textHeight;
    C2D_TextGetDimensions(&m_versiontext, 0.5f, 0.5f, &textWidth, &textHeight);

    // Adjust X so it hugs the right edge with padding
    float versionY = 10.0f;
    float versionX = ui::Dimensions::GetWidth(ui::Screen::Bottom) - textWidth - 10.0f;
    C2D_DrawText(&m_versiontext, 0, versionX, versionY, 1.0f, 0.5f, 0.5f);
}
