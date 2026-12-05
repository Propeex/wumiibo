#include "Download.hpp"
#include "../app.hpp"
#include "../Utils/Misc.hpp"

Download::Download(){
    LightLock_Init(&m_lock);
}

Download::~Download(){

}

void Download::OnStateEnter(App *app){
    (void)app;
    m_textbuf = C2D_TextBufNew(500);
    m_fullreboot = false;
    m_rebootrequired = false;
    SetString("한국어판 개발 중입니다.\n검증된 설치 파일이 배포되기 전까지\n기존 워미보를 덮어쓰지 마세요.\nB 버튼: 돌아가기");
}

void Download::OnStateExit(App *app){
    (void)app;
    C2D_TextBufDelete(m_textbuf);
    if(m_fullreboot){
        Utils::Misc::Reboot();
        while(1);;
    }
    if(m_rebootrequired){
        app->Finalize();
        Utils::Misc::RebootToSelf();
        while(1);;
    }
}

std::optional<ui::States> Download::HandleEvent(){
    /* We mark it as going to menu when infact we'll reboot */
    if(worker.IsDone() && m_rebootrequired)
        return ui::States::MainMenu;

    if(keysDown() & KEY_B)
        return ui::States::MainMenu;
    return {};
}

void Download::RenderLoop(){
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
    auto height = 0.0f, width = 0.0f;
    C2D_TextGetDimensions(&m_text, 0.5f, 0.5f, &width, &height);
    auto y = (ui::Dimensions::GetHeight() - height) / 2;
    LightLock_Lock(&m_lock);
    C2D_DrawText(&m_text, C2D_AlignCenter, 160.0f, y, 1.0f, 0.5f, 0.5f);
    LightLock_Unlock(&m_lock);
}

void Download::SetString(const std::string &str){
    LightLock_Lock(&m_lock);
    m_message = str;
    ui::ParseText(&m_text, m_textbuf, m_message.c_str());
    C2D_TextOptimize(&m_text);
    LightLock_Unlock(&m_lock);
}