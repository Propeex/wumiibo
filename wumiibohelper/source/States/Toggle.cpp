#include "Toggle.hpp"
#include "../app.hpp"
#include "../Utils/Misc.hpp"

Toggle::Toggle(){
}

Toggle::~Toggle(){
}

void Toggle::OnStateEnter(App *app){
    m_textbuf = C2D_TextBufNew(512);
    using Utils::Misc::ModuleFileExists;
    m_changed = false;
    m_active = ModuleFileExists("/luma/sysmodules/0004013000004002.cxi");
    const bool inactive = ModuleFileExists("/luma/sysmodules/wumiibo.cxi");
    m_canChange = m_active != inactive;
    if (!m_canChange) SetString("모듈 파일 확인 필요.\n두 파일이 모두 있거나 미설치 상태입니다.\nB: 돌아가기");
    else if (m_active) SetString("워미보 파일: 활성화\nA: 끄기  B: 돌아가기");
    else SetString("워미보 파일: 비활성화\nA: 켜기  B: 돌아가기");
}

void Toggle::OnStateExit(App *app){
    (void)app;
    C2D_TextBufDelete(m_textbuf);
}

std::optional<ui::States> Toggle::HandleEvent(){
    const u32 keys = hidKeysDown();
    if (keys & KEY_B) return ui::States::MainMenu;
    if ((keys & KEY_A) && m_canChange && !m_changed) {
        if (Utils::Misc::SetWumiiboState(!m_active)) {
            m_changed = true;
            m_active = !m_active;
            SetString(m_active ? "활성화 파일로 변경했습니다.\n재부팅 후 적용. B: 돌아가기" :
                                 "비활성화 파일로 변경했습니다.\n재부팅 후 적용. B: 돌아가기");
        } else SetString("파일 변경 실패. 기존 상태 유지.\nB: 돌아가기");
    }
    return {};
}

void Toggle::RenderLoop(){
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
    auto y = (ui::Dimensions::GetHeight() - 15.0f) / 2;
    C2D_DrawText(&m_text, C2D_AlignCenter, 160.0f, y, 1.0f, 0.5f, 0.5f);
}

void Toggle::SetString(const std::string &str){
    C2D_TextBufClear(m_textbuf);
    m_message = str;
    ui::ParseText(&m_text, m_textbuf, m_message.c_str());
    C2D_TextOptimize(&m_text);
}