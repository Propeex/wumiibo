#include "AmiiboSelection.hpp"
#include "../app.hpp"
#include "../Amiibos.hpp"
#include "../Utils/ImageCache.hpp"
#include "../../../source/KoreanSearch.h"
#include "../../../source/AmiiboIndex.h"
#include "../../../source/IndexGlyphs.h"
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
    int index=m_folderMode?-1:SelectedIndex();
    if(index==m_imageIndex)return;
    // No graphics work on a background thread. Sync before freeing a texture
    // that may still be referenced by the previous frame.
    C3D_FrameSync();
    if(m_sheet){C2D_SpriteSheetFree(m_sheet);m_sheet=nullptr;}
    m_imageIndex=index;
    if(index>=0){
        const auto& id=m_amiibos[index].second;
        if(id.size()==18){
            const auto name=id.substr(2)+".t3x";
            m_sheet=C2D_SpriteSheetLoad((std::string(Utils::Images::Root)+"/"+name).c_str());
            if(!m_sheet)m_sheet=C2D_SpriteSheetLoad(("romfs:/images/"+name).c_str());
        }
    }
}
void AmiiboSelection::UpdateStatus(){
    const int index=m_folderMode?-1:SelectedIndex();
    std::string info=m_folderMode?"아미보 시리즈 선택":
        std::string(AmiiboIndex::SeriesName(m_series))+"\n검색: "+(m_query.empty()?std::string("전체"):m_query)+"\n"+
        std::to_string(index<0?0:m_selected+1)+"/"+std::to_string(m_view.size())+"개";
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
    ui::ParseText(&m_help,m_info,m_folderMode?"A 열기  B 돌아가기":"SELECT 검색  X 초기화\nB 시리즈 목록");C2D_TextOptimize(&m_help);
    ui::ParseText(&m_empty,m_info,"검색 결과 없음");C2D_TextOptimize(&m_empty);
}
void AmiiboSelection::BuildView(){
    m_view.clear();
    for(size_t i=0;i<m_amiibos.size();++i){
        const auto& a=m_amiibos[i];
        if(!KoreanSearch::Match(a.first.c_str(),m_query.c_str()))continue;
        const int raw=Field(a.second,14);
        const int series=raw>=0&&raw<23?raw:256;
        if(m_series>=0&&series!=m_series)continue;
        m_view.push_back(i);
    }
    std::stable_sort(m_view.begin(),m_view.end(),[this](int a,int b){
        int x=AmiiboIndex::Group(m_amiibos[a].first.c_str()),y=AmiiboIndex::Group(m_amiibos[b].first.c_str());
        return x<y;
    });
    std::fill(m_jump,m_jump+41,-1);
    for(size_t i=0;i<m_view.size();++i){int g=AmiiboIndex::Group(m_amiibos[m_view[i]].first.c_str());if(m_jump[g]<0)m_jump[g]=int(i);}
    m_selected=m_top=0;m_touching=false;m_indexPage=0;
    m_lastMove=osGetTime();UpdateStatus();LoadSelectedImage();
}
void AmiiboSelection::BuildFolders(){
    m_folders.clear();
    bool seen[257]{};
    for(const auto& a:m_amiibos){int n=Field(a.second,14);seen[n>=0&&n<23?n:256]=true;}
    for(int i=0;i<23;++i)if(seen[i])m_folders.push_back(i);
    if(seen[256])m_folders.push_back(256);
    m_folderTexts.resize(m_folders.size());
    for(size_t i=0;i<m_folders.size();++i){
        ui::ParseText(&m_folderTexts[i],m_names,AmiiboIndex::SeriesName(m_folders[i]));
        C2D_TextOptimize(&m_folderTexts[i]);
    }
    m_folderMode=true;m_folderCursor=0;m_status.clear();
    UpdateStatus();LoadSelectedImage();
}
void AmiiboSelection::OpenFolder(){
    if(m_folders.empty())return;
    m_series=m_folders[m_folderCursor];m_folderMode=false;m_query.clear();m_status.clear();
    BuildView();
}
void AmiiboSelection::Jump(int group){
    if(group<0||group>=41||m_jump[group]<0||m_selected==m_jump[group])return;
    m_selected=m_jump[group];m_top=std::max(0,std::min(m_selected,static_cast<int>(m_view.size())-kRows));
    m_lastMove=osGetTime();UpdateStatus();
}
void AmiiboSelection::OnStateEnter(App* app){
    m_amiibos=app->GetJsonManager().GetAmiibosForTitles(app->GetTitle());
    m_names=C2D_TextBufNew(16000);m_info=C2D_TextBufNew(1000);
    m_optiontexts.resize(m_amiibos.size());
    for(size_t i=0;i<m_amiibos.size();++i){
        ui::ParseText(&m_optiontexts[i],m_names,m_amiibos[i].first.c_str());
        C2D_TextOptimize(&m_optiontexts[i]);
    }
    m_series=-1;m_query.clear();m_status.clear();m_imageIndex=-2;
    m_indexBuf=C2D_TextBufNew(256);
    for(int i=14;i<41;++i){ui::ParseText(&m_indexTexts[i],m_indexBuf,AmiiboIndex::Label(i));C2D_TextOptimize(&m_indexTexts[i]);}
    for(int i=0;i<3;++i){ui::ParseText(&m_indexHeader[i],m_indexBuf,AmiiboIndex::PageLabel(i));C2D_TextOptimize(&m_indexHeader[i]);}
    hidSetRepeatParameters(18,4);BuildFolders();
}
void AmiiboSelection::OnStateExit(App*){
    C3D_FrameSync();
    if(m_sheet){C2D_SpriteSheetFree(m_sheet);m_sheet=nullptr;}
    C2D_TextBufDelete(m_names);C2D_TextBufDelete(m_info);
    C2D_TextBufDelete(m_indexBuf);m_indexBuf=nullptr;
    m_optiontexts.clear();m_amiibos.clear();m_view.clear();m_folderTexts.clear();m_folders.clear();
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
    m_touching=false;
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
    if(m_folderMode){
        if(down&KEY_B)return ui::GameSelection;
        if(down&KEY_A){OpenFolder();return {};}
        int delta=0;if(keys&KEY_UP)--delta;if(keys&KEY_DOWN)++delta;
        if(keys&KEY_LEFT)delta-=kRows;if(keys&KEY_RIGHT)delta+=kRows;
        if(!m_folders.empty()&&delta){int n=m_folders.size();m_folderCursor=(m_folderCursor+delta)%n;if(m_folderCursor<0)m_folderCursor+=n;}
        return {};
    }
    if(down&KEY_B){m_folderMode=true;m_status.clear();UpdateStatus();LoadSelectedImage();return {};}
    if(down&KEY_SELECT){Search();return {};}
    if(down&KEY_X){m_query.clear();BuildView();return {};}
    int delta=0;if(keys&KEY_UP)--delta;if(keys&KEY_DOWN)++delta;
    if(keys&KEY_LEFT)delta-=kRows;if(keys&KEY_RIGHT)delta+=kRows;
    if(delta)Move(delta,true);
    touchPosition touch{};hidTouchRead(&touch);
    bool held=hidKeysHeld()&KEY_TOUCH;
    if(held&&!m_touching&&AmiiboIndex::Header(touch.px,touch.py))m_indexPage=(m_indexPage+1)%3;
    if(held){
        int group=AmiiboIndex::Hit(m_indexPage,touch.px,touch.py);
        if(group>=0)Jump(group);
    }
    m_touching=held;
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
    if(!m_folderMode&&SelectedIndex()>=0){
        C2D_DrawText(&m_details,0,155,125,1,0.45f,0.45f);
        if(m_sheet&&m_imageIndex==SelectedIndex()){
            auto img=C2D_SpriteSheetGetImage(m_sheet,0);
            C2D_DrawImageAt(img,20,106,1);
        }
    }
    C2D_SceneBegin(bottom);C2D_TargetClear(bottom,bg);ui::Elements::DrawBars(ui::Bottom);
    if(m_folderMode){
        int start=m_folderCursor/kRows*kRows;
        for(int i=start;i<(int)m_folders.size()&&i<start+kRows;++i){
            float y=20+(i-start)*kRowHeight;
            if(i==m_folderCursor)C2D_DrawRectSolid(0,y,.5f,320,kRowHeight,0x50227ee6);
            C2D_DrawText(&m_folderTexts[i],C2D_AlignLeft,10,y,1,.48f,.48f);
        }
    }else{
        if(m_view.empty())C2D_DrawText(&m_empty,C2D_AlignCenter,140,100,1,.5f,.5f);
        for(int i=0;i<kRows&&m_top+i<(int)m_view.size();++i){
            int row=m_top+i;float y=20+i*kRowHeight;
            if(row==m_selected)C2D_DrawRectSolid(0,y,.5f,278,kRowHeight,0x50227ee6);
            // Fit to the available list area instead of painting across the index.
            float w=0,h=0;C2D_TextGetDimensions(&m_optiontexts[m_view[row]],.48f,.48f,&w,&h);
            float scale=w>270?.48f*270/w:.48f;
            C2D_DrawText(&m_optiontexts[m_view[row]],C2D_AlignLeft,5,y,1,scale,scale);
        }
        C2D_DrawRectSolid(280,5,.7f,40,197,C2D_Color32(221,229,237,255));
        C2D_DrawText(&m_indexHeader[m_indexPage],C2D_AlignCenter|C2D_WithColor,300,5,1,.34f,.34f,C2D_Color32(20,95,180,255));
        // Availability is precomputed when the filtered view changes.
        for(int row=0;row<AmiiboIndex::Rows(m_indexPage);++row){
            int g=AmiiboIndex::Key(m_indexPage,row);
            const u32 color=m_jump[g]>=0?C2D_Color32(20,95,180,255):C2D_Color32(150,155,160,255);
            if(g<INDEX_GLYPH_COUNT){
                for(int y=0;y<INDEX_GLYPH_SIDE;++y){
                    for(int x=0;x<INDEX_GLYPH_SIDE;){
                        if(!(index_glyphs[g][y]&(1u<<(INDEX_GLYPH_SIDE-1-x)))){++x;continue;}
                        int start=x;
                        do{++x;}while(x<INDEX_GLYPH_SIDE&&(index_glyphs[g][y]&(1u<<(INDEX_GLYPH_SIDE-1-x))));
                        C2D_DrawRectSolid(295+start,21+13*row+y,1,x-start,1,color);
                    }
                }
            }else C2D_DrawText(&m_indexTexts[g],C2D_AlignCenter|C2D_WithColor,300,20+13*row,1,.38f,.38f,color);
        }
    }
    C2D_DrawText(&m_help,C2D_AlignCenter,160,201,1,.42f,.42f);
}
