#include "AmiiboSelection.hpp"
#include "../app.hpp"
#include "../Amiibos.hpp"
#include "../../../source/KoreanSearch.h"
#include <algorithm>
#include <cstdlib>

namespace {
constexpr int kRows=12,kRowHeight=15;
int Field(const std::string& id,size_t pos) {
    if(id.size()!=18)return -1;
    return strtol(id.substr(pos,2).c_str(),nullptr,16);
}
}
int AmiiboSelection::SelectedIndex() const {
    return m_selected>=0&&static_cast<size_t>(m_selected)<m_view.size()?m_view[m_selected]:-1;
}
void AmiiboSelection::LoadSelectedImage() {
    int index=SelectedIndex();
    if(index==m_imageIndex)return;
    // No graphics work on a background thread. Sync before freeing a texture
    // that may still be referenced by the previous frame.
    C3D_FrameSync();
    if(m_sheet){C2D_SpriteSheetFree(m_sheet);m_sheet=nullptr;}
    m_imageIndex=index;
    if(index>=0){
        const auto& id=m_amiibos[index].second;
        if(id.size()==18)m_sheet=C2D_SpriteSheetLoad(("romfs:/images/"+id.substr(2)+".t3x").c_str());
    }
}
void AmiiboSelection::UpdateStatus(){
    const int index=SelectedIndex();
    std::string info="검색: "+(m_query.empty()?std::string("전체"):m_query)+"\n";
    info+="종류: "+(m_type<0?std::string("전체"):g_type[m_type])+"\n";
    info+="시리즈: "+(m_series<0?std::string("전체"):g_gamesseriesmap[m_series])+"\n";
    info+=std::to_string(index<0?0:m_selected+1)+"/"+std::to_string(m_view.size())+"개";
    std::string detail;
    if(index>=0){
        const auto& item=m_amiibos[index];
        int t=Field(item.second,8),s=Field(item.second,14);
        detail=item.first+"\n";
        if(t>=0&&static_cast<size_t>(t)<g_type.size())detail+=g_type[t]+"\n";
        if(s>=0&&static_cast<size_t>(s)<g_gamesseriesmap.size())detail+=g_gamesseriesmap[s];
    }
    const auto key=info+"\n"+detail;
    if(key==m_status)return;
    m_status=key;
    C3D_FrameSync();
    C2D_TextBufClear(m_info);
    ui::ParseText(&m_title,m_info,info.c_str());C2D_TextOptimize(&m_title);
    ui::ParseText(&m_details,m_info,detail.c_str());C2D_TextOptimize(&m_details);
    ui::ParseText(&m_help,m_info,"SELECT 검색  X 초기화\nL 종류  R 시리즈  B 돌아가기");C2D_TextOptimize(&m_help);
    ui::ParseText(&m_empty,m_info,"검색 결과 없음");C2D_TextOptimize(&m_empty);
}
void AmiiboSelection::BuildView(){
    m_view.clear();
    for(size_t i=0;i<m_amiibos.size();++i){
        const auto& a=m_amiibos[i];
        if(!KoreanSearch::Match(a.first.c_str(),m_query.c_str()))continue;
        if(m_type>=0&&Field(a.second,8)!=m_type)continue;
        if(m_series>=0&&Field(a.second,14)!=m_series)continue;
        m_view.push_back(i);
    }
    m_selected=m_top=0;m_momentum=m_drag=m_speed=0;m_touching=false;
    m_lastMove=osGetTime();UpdateStatus();LoadSelectedImage();
}
void AmiiboSelection::OnStateEnter(App* app){
    m_amiibos=app->GetJsonManager().GetAmiibosForTitles(app->GetTitle());
    m_names=C2D_TextBufNew(16000);m_info=C2D_TextBufNew(1000);
    m_optiontexts.resize(m_amiibos.size());
    for(size_t i=0;i<m_amiibos.size();++i){
        ui::ParseText(&m_optiontexts[i],m_names,m_amiibos[i].first.c_str());
        C2D_TextOptimize(&m_optiontexts[i]);
    }
    m_type=m_series=-1;m_query.clear();m_status.clear();m_imageIndex=-2;
    hidSetRepeatParameters(18,4);BuildView();
}
void AmiiboSelection::OnStateExit(App*){
    C3D_FrameSync();
    if(m_sheet){C2D_SpriteSheetFree(m_sheet);m_sheet=nullptr;}
    C2D_TextBufDelete(m_names);C2D_TextBufDelete(m_info);
    m_optiontexts.clear();m_amiibos.clear();m_view.clear();
}
void AmiiboSelection::Search(){
    SwkbdState keyboard;
    char text[96]{};
    swkbdInit(&keyboard,SWKBD_TYPE_NORMAL,2,30);
    swkbdSetHintText(&keyboard,"아미보 이름 또는 초성");
    swkbdSetInitialText(&keyboard,m_query.c_str());
    swkbdSetButton(&keyboard,SWKBD_BUTTON_LEFT,"취소",false);
    swkbdSetButton(&keyboard,SWKBD_BUTTON_RIGHT,"검색",true);
    C3D_FrameSync();
    if(swkbdInputText(&keyboard,text,sizeof(text))==SWKBD_BUTTON_RIGHT){
        m_query=text;BuildView();
    }
    m_touching=false;m_momentum=0;
}
void AmiiboSelection::Move(int delta,bool wrap){
    const int n=m_view.size();if(!n||!delta)return;
    const int old=m_selected;
    if(wrap){m_selected=(m_selected+delta)%n;if(m_selected<0)m_selected+=n;}
    else m_selected=std::max(0,std::min(n-1,m_selected+delta));
    if(m_selected<m_top)m_top=m_selected;
    if(m_selected>=m_top+kRows)m_top=m_selected-kRows+1;
    if(m_selected!=old){m_lastMove=osGetTime();UpdateStatus();}
}
std::optional<ui::States> AmiiboSelection::HandleEvent(){
    const u32 down=hidKeysDown();
    const u32 keys=down|(hidKeysDownRepeat()&(KEY_DOWN|KEY_UP|KEY_LEFT|KEY_RIGHT));
    if(down&KEY_B)return ui::GameSelection;
    if(down&KEY_SELECT){Search();return {};}
    if(down&KEY_X){m_type=m_series=-1;m_query.clear();BuildView();return {};}
    if(down&KEY_L){m_type=((m_type+2)%(g_type.size()+1))-1;BuildView();return {};}
    if(down&KEY_R){m_series=((m_series+2)%(g_gamesseriesmap.size()+1))-1;BuildView();return {};}
    int delta=0;if(keys&KEY_UP)--delta;if(keys&KEY_DOWN)++delta;
    if(keys&KEY_LEFT)delta-=kRows;if(keys&KEY_RIGHT)delta+=kRows;
    if(delta){m_momentum=0;Move(delta,true);}
    touchPosition touch{};hidTouchRead(&touch);
    bool held=(hidKeysHeld()&KEY_TOUCH)&&touch.py>=20&&touch.py<200;
    if(held){
        if(!m_touching){m_lastY=touch.py;m_drag=m_speed=m_momentum=0;}
        else{
            int change=m_lastY-int(touch.py);m_lastY=touch.py;m_drag+=change;
            m_speed=(2*m_speed+4*change)/3;
            int steps=m_drag/kRowHeight;m_drag%=kRowHeight;Move(steps,false);
        }
        m_touching=true;
    }else{
        if(m_touching){m_momentum=std::max(-75,std::min(75,m_speed));m_touching=false;}
        if(m_momentum&&++m_frame%2==0){
            m_drag+=m_momentum;int steps=m_drag/kRowHeight;m_drag%=kRowHeight;
            Move(steps,false);m_momentum=m_momentum*3/4;
        }
    }
    // Don't repeatedly decode images while the user is scrolling.
    if(osGetTime()-m_lastMove>=120)LoadSelectedImage();
    return {};
}
void AmiiboSelection::RenderLoop(){
    auto top=ui::g_RenderTarget.GetRenderTarget(ui::Top);
    auto bottom=ui::g_RenderTarget.GetRenderTarget(ui::Bottom);
    auto bg=C2D_Color32(236,240,241,255);
    C2D_SceneBegin(top);C2D_TargetClear(top,bg);ui::Elements::DrawBars(ui::Top);
    C2D_DrawText(&m_title,0,10,18,1,0.46f,0.46f);
    if(SelectedIndex()>=0){
        C2D_DrawText(&m_details,0,155,125,1,0.45f,0.45f);
        if(m_sheet&&m_imageIndex==SelectedIndex()){
            auto img=C2D_SpriteSheetGetImage(m_sheet,0);
            C2D_DrawImageAt(img,20,106,1);
        }
    }
    C2D_SceneBegin(bottom);C2D_TargetClear(bottom,bg);ui::Elements::DrawBars(ui::Bottom);
    if(m_view.empty())C2D_DrawText(&m_empty,C2D_AlignCenter,160,100,1,.5f,.5f);
    for(int i=0;i<kRows&&m_top+i<(int)m_view.size();++i){
        int row=m_top+i;float y=20+i*kRowHeight;
        if(row==m_selected)C2D_DrawRectSolid(0,y,.5f,320,kRowHeight,0x50227ee6);
        C2D_DrawText(&m_optiontexts[m_view[row]],C2D_AlignLeft,5,y,1,.48f,.48f);
    }
    C2D_DrawText(&m_help,C2D_AlignCenter,160,201,1,.42f,.42f);
}
