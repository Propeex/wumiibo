#include <cstdio>
#include "AmiiboSelection.hpp"
#include "../app.hpp"
#include "../Amiibos.hpp"
#include "../Utils/Misc.hpp"

void AmiiboSelection::LoadSelectedImage() {
    if (m_sheet) { C2D_SpriteSheetFree(m_sheet); m_sheet = nullptr; }
    if (m_selected < 0 || static_cast<size_t>(m_selected) >= m_amiibos.size()) return;
    const auto loc = "romfs:/images/" + m_amiibos[m_selected].second.substr(2) + ".t3x";
    m_sheet = C2D_SpriteSheetLoad(loc.c_str());
}

AmiiboSelection::AmiiboSelection(){
    LightEvent_Init(&m_event, RESET_ONESHOT);
    LightLock_Init(&m_lock);
    m_page = 0;
    m_prevpage = 0;
    m_selected = 0;
}

AmiiboSelection::~AmiiboSelection(){
}

void AmiiboSelection::OnStateEnter(App *app){
    m_page = 0;
    m_prevpage = 0;
    m_selected = 0;
    hidSetRepeatParameters(20, 5);
    
    auto tid = app->GetTitle();
    m_tid = tid;
    m_amiibos = app->GetJsonManager().GetAmiibosForTitles(tid);
    m_textbuf = C2D_TextBufNew(16000);
    m_statusbuf = C2D_TextBufNew(256);
    m_optiontexts.resize(m_amiibos.size());
    for(int i = 0; i < (int)m_amiibos.size(); i++){
        std::string amiiboname = std::get<0>(m_amiibos[i]);
        ui::ParseText(&m_optiontexts[i], m_textbuf, amiiboname.c_str());
        C2D_TextOptimize(&m_optiontexts[i]);
    }
    /* This is probably better to do every frame but idc */
    m_pagestexts.resize(std::max<size_t>(1, (m_amiibos.size() + 13) / 14));
    int i = 0;
    do{
        std::string page = "페이지: " + std::to_string(i + 1) + "/" + std::to_string(m_pagestexts.size());
        ui::ParseText(&m_pagestexts[i], m_textbuf, page.c_str());
        C2D_TextOptimize(&m_pagestexts[i]);
        i++;
    }while(i < m_pagestexts.size());

    /* Select an amiibo + Amiibo Name + Type + Series */
    m_extrastexts.resize(4);
    std::string s = "아미보 선택";
    ui::ParseText(&m_extrastexts[0], m_textbuf, s.c_str());
    C2D_TextOptimize(&m_extrastexts[0]);

    /* -- */
    m_gameseriestext.resize(g_gamesseriesmap.size());
    for(int i = 0; i < g_gamesseriesmap.size(); i++){
        s = "시리즈: " + g_gamesseriesmap[i];
        ui::ParseText(&m_gameseriestext[i], m_textbuf, s.c_str());
        C2D_TextOptimize(&m_gameseriestext[i]);
    }
    m_amiibotypetext.resize(g_type.size());
    for(int i = 0; i < g_type.size(); i++){
        s = "종류: " + g_type[i];
        ui::ParseText(&m_amiibotypetext[i], m_textbuf, s.c_str());
        C2D_TextOptimize(&m_amiibotypetext[i]);
    }

    SetString(" ");
    LoadSelectedImage();
}

void AmiiboSelection::OnStateExit(App *app){
    (void)app;
    if (m_sheet) { C2D_SpriteSheetFree(m_sheet); m_sheet = nullptr; }
    m_optiontexts.clear();
    m_optiontexts.shrink_to_fit();
    m_extrastexts.clear();
    m_extrastexts.shrink_to_fit();
    m_pagestexts.clear();
    m_pagestexts.shrink_to_fit();
    m_gameseriestext.clear();
    m_amiibotypetext.clear();
    C2D_TextBufDelete(m_statusbuf);
    C2D_TextBufDelete(m_textbuf);
}

std::optional<ui::States> AmiiboSelection::HandleEvent(){
    const u32 keys = hidKeysDown() | (hidKeysDownRepeat() & (KEY_DOWN | KEY_UP | KEY_LEFT | KEY_RIGHT));
    if (keys & KEY_B) return ui::States::GameSelection;
    if (m_amiibos.empty()) return {};
    const int old = m_selected;
    if (keys & KEY_DOWN) ++m_selected;
    if (keys & KEY_UP) --m_selected;
    if (keys & KEY_RIGHT) m_selected += 14;
    if (keys & KEY_LEFT) m_selected -= 14;
    const int n = static_cast<int>(m_amiibos.size());
    m_selected = (m_selected % n + n) % n;
    m_page = m_selected / 14;
    if (old != m_selected) LoadSelectedImage();
    if (keys & KEY_A) {
        const auto& item = m_amiibos[m_selected];
        char hex[20];
        snprintf(hex, sizeof(hex), "%016llX", (unsigned long long)m_tid);
        Utils::Misc::CreateBin(item.first, item.second.substr(2), "/wumiibo", hex);
        SetString("저장 요청 완료");
    }
    return {};
}

void AmiiboSelection::RenderLoop(){
    auto top = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Top);
    auto bottom = ui::g_RenderTarget.GetRenderTarget(ui::Screen::Bottom);

    /* Top */
    C2D_SceneBegin(top);
    C2D_TargetClear(top, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Top);
    auto screenwidth = ui::Dimensions::GetWidth(ui::Screen::Top);
    auto screenheight = ui::Dimensions::GetHeight();
    C2D_DrawText(&m_pagestexts[m_page], 0, 10.0f, 210.0f, 1.0f, 0.5f, 0.5f);
    LightLock_Lock(&m_lock);
    C2D_DrawText(&m_extrastexts[2], 0, 160.0f, 210.0f, 1.0f, 0.5f, 0.5f);
    LightLock_Unlock(&m_lock);
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint, 1.0f);
    if (m_amiibos.empty()) return;
    C2D_DrawText(&m_optiontexts[m_selected], 0, 160.0f, (screenheight - (15.0f * 3)) / 2, 1.0f, 0.5f, 0.5f);
    auto type = std::get<1>(m_amiibos[m_selected]).substr(8, 2);
    int n = strtol(type.c_str(), nullptr, 16);
    if (n >= 0 && static_cast<size_t>(n) < m_amiibotypetext.size()) C2D_DrawText(&m_amiibotypetext[n], 0, 160.0f, (screenheight - (15.0f * 2)) / 2 + 5.0f, 1.0f, 0.5f, 0.5f);
    auto gameseriesid = std::get<1>(m_amiibos[m_selected]).substr(14, 2);
    n = strtol(gameseriesid.c_str(), nullptr, 16);
    if (n >= 0 && static_cast<size_t>(n) < m_gameseriestext.size()) C2D_DrawText(&m_gameseriestext[n], 0, 160.0f, (screenheight - 15.0f) / 2 + 10.0f, 1.0f, 0.5f, 0.5f);

    if (m_sheet) {
        auto image = C2D_SpriteSheetGetImage(m_sheet, 0);
        C2D_DrawImageAt(image, 20.0f, (screenheight - image.subtex->height) / 2, 1.0f, &tint);
    } else {
        ui::Elements::Icon::GetInstance().DrawIconInMiddle(ui::Screen::Top, true);
    }
    /* Bottom */
    C2D_SceneBegin(bottom);
    C2D_TargetClear(bottom, C2D_Color32(0xEC, 0xF0, 0xF1, 0xFF));
    ui::Elements::DrawBars(ui::Screen::Bottom);
    C2D_DrawText(&m_extrastexts[0], C2D_AlignCenter, 160.0f, 5.0f, 1.0f, 0.5f, 0.5f);
    auto y = 20.0f, x = 5.0f;
    for(int i = 0; i < 14 && (m_page * 14) + i < (int)m_optiontexts.size(); i++){
        int entry = (m_page * 14) + i;
        if(entry == m_selected)
            C2D_DrawRectSolid (0.0f, y, 0.5f, 320.0f, 15.0f, 0x50227ee6);
        C2D_DrawText(&m_optiontexts[entry], C2D_AlignLeft, x, y, 1.0f, 0.5f, 0.5f);
        y += 15.0f;
    }
}

void AmiiboSelection::SetString(const std::string &str){
    LightLock_Lock(&m_lock);
    m_message = str;
    C2D_TextBufClear(m_statusbuf);
    ui::ParseText(&m_extrastexts[2], m_statusbuf, m_message.c_str());
    C2D_TextOptimize(&m_extrastexts[2]);
    LightLock_Unlock(&m_lock);
}