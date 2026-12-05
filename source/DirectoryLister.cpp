#include "DirectoryLister.h"
#include <cstring>
#include <algorithm>
#include <cstdio>
#include "KoreanSearch.h"
#define NO_OF_AMIIBOS_PER_PAGE 10
extern "C" {
    #include "input.h"
    #include "draw.h"
}

Result DirectoryLister::PopulateEntries(const char *directory)
{
    m_readentries = 0;
    memset(m_ids, 0, sizeof(m_ids));
    u16 pathStorage[WUMIIBO_PATH_BYTES];
    FS_Path path;
    if(!MakeUtf8Path(directory, pathStorage, path)) return -1;
    Result ret = FSUSER_OpenArchive(&m_archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, NULL));
    if(R_FAILED(ret)) return ret;
    ret = FSUSER_OpenDirectory(&m_fshandle, m_archive, path);
    if(R_FAILED(ret)) { FSUSER_CloseArchive(m_archive); return ret; }
    memmove(m_filename, directory, strlen(directory) + 1);
    memset(&m_entries[0], 0, sizeof(m_entries[0]));
    memcpy(m_entries[0].name, "...", 4);
    m_entries[0].attributes = FS_ATTRIBUTE_DIRECTORY;
    m_readentries = 1;
    FS_DirectoryEntry entry;
    u32 count;
    while(m_readentries < WUMIIBO_MAX_ENTRIES) {
        ret = FSDIR_Read(m_fshandle, &count, 1, &entry);
        if(R_FAILED(ret) || count == 0) break;
        u8 utf8name[sizeof(m_entries[0].name)] = {};
        ssize_t len = utf16_to_utf8(utf8name, entry.name, sizeof(utf8name) - 1);
        if(len <= 0 || static_cast<size_t>(len) >= sizeof(utf8name)) continue;
        utf8name[len] = 0;
        // Filter non-amiibo files; prevent silently opening truncated paths.
        if(utf8name[0] == '.') continue; // internal registry and favorite metadata
        const bool dir = entry.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(!dir && (len < 4 || strcmp((const char*)utf8name + len - 4, ".bin") != 0)) continue;
        if(strlen(m_filename) + 1 + len >= sizeof(m_filename)) continue;
        auto &item = m_entries[m_readentries++];
        memset(&item, 0, sizeof(item));
        memcpy(item.name, utf8name, len + 1);
        item.attributes = entry.attributes;
    }
    FSDIR_Close(m_fshandle);
    FSUSER_CloseArchive(m_archive);
    if(R_FAILED(ret)) return ret;
    std::sort(m_entries + 1, m_entries + m_readentries, [](const DirectoryLister_Filename& a, const DirectoryLister_Filename& b) {
        bool ad = a.attributes & FS_ATTRIBUTE_DIRECTORY, bd = b.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(ad != bd) return ad;
        bool ak = a.name[0] >= 0x80, bk = b.name[0] >= 0x80;
        if(ak != bk) return ak;
        return strcmp((const char*)a.name, (const char*)b.name) < 0;
    });
    return 0;
}

namespace {
constexpr u32 kMagic = 0x3246564b;
const char* const types[] = {"전체 종류", "피규어", "카드", "털실"};
const char* const series[] = {"전체 시리즈", "슈퍼 스매시브라더스", "슈퍼 마리오", "Chibi-Robo", "요시 울리 월드", "스플래툰", "동물의 숲", "8-Bit Mario", "Skylanders", "08", "젤다의 전설", "Shovel Knight", "0B", "별의 커비", "포켓몬스터", "마리오 스포츠 슈퍼스타즈", "몬스터헌터", "BoxBoy!", "피크민", "파이어 엠블렘", "메트로이드", "기타", "록맨", "Diablo"};
const char* const jamo[] = {"ㄱ","ㄲ","ㄴ","ㄷ","ㄸ","ㄹ","ㅁ","ㅂ","ㅃ","ㅅ","ㅆ","ㅇ","ㅈ","ㅉ","ㅊ","ㅋ","ㅌ","ㅍ","ㅎ"};
constexpr u64 kBadId = ~u64(0);
void WaitRelease() { while(getKeysPressed() & 0xfff) svcSleepThread(10000000LL); }
struct Repeat {
    u32 old = 0, dir = 0;
    unsigned ticks = 0;
    u32 Poll() {
        const u32 held = getKeysPressed() & 0xfff;
        u32 down = held & ~old;
        old = held;
        const u32 d = held & DPAD_BUTTONS;
        if (d != dir) { dir=d; ticks=0; }
        else if (d) {
            ++ticks;
            if (ticks>=30 && (ticks-30) % (ticks>=110 ? 4 : 8) == 0) down |= d;
        }
        return down;
    }
    u32 Wait() { for(;;) { svcSleepThread(10000000LL); u32 k=Poll(); if(k)return k; } }
};
void Alert(const char* message) {
    Draw_ClearFramebuffer(); Draw_DrawString(5, 24, COLOR_WHITE, message);
    Draw_DrawString(5, 222, COLOR_TITLE, "버튼: 돌아가기"); Draw_FlushFramebuffer(); waitInput();
}
}

u32 DirectoryLister::FavoriteChecksum(const FavoriteData& d) {
    u32 h=2166136261u;
    const u32 fields[]={d.magic,d.generation,d.count};
    for(u32 x:fields) for(unsigned i=0;i<4;++i){h^=(x>>(i*8))&255;h*=16777619u;}
    for(size_t i=0;i<d.count;++i) for(unsigned j=0;j<8;++j){h^=(d.ids[i]>>(8*j))&255;h*=16777619u;}
    for(size_t i=0;i<d.count;++i)for(unsigned j=0;j<4;++j){h^=(d.hints[i]>>(8*j))&255;h*=16777619u;}
    return h;
}
bool DirectoryLister::ReadFavorites(unsigned slot, FavoriteData& d) {
    char p[WUMIIBO_PATH_BYTES];
    if(snprintf(p,sizeof(p),"%s/.kr-favorites-%u",m_root,slot)>=(int)sizeof(p))return false;
    u16 storage[WUMIIBO_PATH_BYTES]; FS_Path path;
    if(!MakeUtf8Path(p,storage,path))return false;
    Handle f=0; if(R_FAILED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,NULL),path,FS_OPEN_READ,0)))return false;
    u32 n=0; u64 size=0;
    Result r=FSFILE_GetSize(f,&size);
    if(R_SUCCEEDED(r) && size==sizeof(d)) r=FSFILE_Read(f,&n,0,&d,sizeof(d));
    FSFILE_Close(f);
    return R_SUCCEEDED(r)&&n==sizeof(d)&&d.magic==kMagic&&d.count<=WUMIIBO_MAX_ENTRIES&&d.checksum==FavoriteChecksum(d);
}
void DirectoryLister::SetGameRoot(const char* directory) {
    m_root[0]=0; m_favSlot=-1; memset(&m_favorites,0,sizeof(m_favorites));
    m_onlyFavorites=false; m_query[0]=0; m_type=m_series=-1;
    if(!directory||strlen(directory)>=sizeof(m_root))return;
    strcpy(m_root,directory);
    if(strcmp(directory,"/wumiibo")==0)return;
    if(ReadFavorites(0,m_favorites))m_favSlot=0;
    else memset(&m_favorites,0,sizeof(m_favorites));
    if(ReadFavorites(1,m_scratch)&&(m_favSlot<0||m_scratch.generation>m_favorites.generation)){
        m_favorites=m_scratch; m_favSlot=1;
    }
}
bool DirectoryLister::SaveFavorites() {
    if(!m_root[0]||strcmp(m_root,"/wumiibo")==0)return false;
    const unsigned slot=m_favSlot==0?1:0;
    char p[WUMIIBO_PATH_BYTES];
    if(snprintf(p,sizeof(p),"%s/.kr-favorites-%u",m_root,slot)>=(int)sizeof(p))return false;
    u16 storage[WUMIIBO_PATH_BYTES]; FS_Path path;
    if(!MakeUtf8Path(p,storage,path))return false;
    m_favorites.magic=kMagic; ++m_favorites.generation; m_favorites.checksum=FavoriteChecksum(m_favorites);
    Handle f=0; if(R_FAILED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,NULL),path,FS_OPEN_WRITE|FS_OPEN_CREATE,0)))return false;
    u32 n=0; Result r=FSFILE_SetSize(f,sizeof(m_favorites));
    if(R_SUCCEEDED(r))r=FSFILE_Write(f,&n,0,&m_favorites,sizeof(m_favorites),FS_WRITE_FLUSH);
    Result closed=FSFILE_Close(f);
    if(R_FAILED(r)||R_FAILED(closed)||n!=sizeof(m_favorites)||!ReadFavorites(slot,m_scratch)||memcmp(&m_scratch,&m_favorites,sizeof(m_favorites)))return false;
    m_favSlot=slot; return true;
}
bool DirectoryLister::IsFavorite(u64 id) const {
    if(!id||id==kBadId)return false;
    for(size_t i=0;i<m_favorites.count;++i)if(m_favorites.ids[i]==id)return true;
    return false;
}
u32 DirectoryLister::EntryHint(size_t i) const {
    u32 h=2166136261u;
    for(const char* p=m_filename;*p;++p){h^=(unsigned char)*p;h*=16777619u;}
    h^='/';h*=16777619u;
    for(const u8* p=m_entries[i].name;*p;++p){h^=*p;h*=16777619u;}
    return h;
}
bool DirectoryLister::IsFavoriteHint(u32 hint) const {
    for(size_t i=0;i<m_favorites.count;++i)if(m_favorites.hints[i]==hint)return true;
    return false;
}
bool DirectoryLister::ToggleFavorite(u64 id,u32 hint) {
    if(!id||id==kBadId)return false;
    if(IsFavorite(id)){
        for(size_t i=0;i<m_favorites.count;++i)if(m_favorites.ids[i]==id){
            --m_favorites.count;
            m_favorites.ids[i]=m_favorites.ids[m_favorites.count];
            m_favorites.hints[i]=m_favorites.hints[m_favorites.count];
            m_favorites.ids[m_favorites.count]=0;m_favorites.hints[m_favorites.count]=0;break;
        }
    }else{
        if(m_favorites.count>=WUMIIBO_MAX_ENTRIES)return false;
        m_favorites.ids[m_favorites.count]=id;
        m_favorites.hints[m_favorites.count++]=hint;
    }
    if(SaveFavorites())return true;
    if(m_favSlot<0||!ReadFavorites(m_favSlot,m_favorites))memset(&m_favorites,0,sizeof(m_favorites));
    return false;
}
u64 DirectoryLister::EntryId(size_t i) {
    if(i>=m_readentries||(m_entries[i].attributes&FS_ATTRIBUTE_DIRECTORY))return kBadId;
    if(m_ids[i])return m_ids[i];
    m_ids[i]=kBadId;
    char pathbuf[WUMIIBO_PATH_BYTES];
    if(snprintf(pathbuf,sizeof(pathbuf),"%s/%s",m_filename,(const char*)m_entries[i].name)>=(int)sizeof(pathbuf))return kBadId;
    u16 storage[WUMIIBO_PATH_BYTES];FS_Path path;
    if(!MakeUtf8Path(pathbuf,storage,path))return kBadId;
    Handle f=0;
    if(R_FAILED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,NULL),path,FS_OPEN_READ,0)))return kBadId;
    u8 bytes[540];u32 n=0;u64 size=0;
    Result r=FSFILE_GetSize(f,&size);
    if(R_SUCCEEDED(r)&&size==sizeof(bytes))r=FSFILE_Read(f,&n,0,bytes,sizeof(bytes));
    FSFILE_Close(f);
    if(R_FAILED(r)||n!=sizeof(bytes)||bytes[2]!=0x0f||bytes[3]!=0xe0||(bytes[12]==0xf1&&bytes[13]==0x10))return kBadId;
    u64 id=0;for(int j=0;j<8;++j)id=(id<<8)|bytes[0x1dc+j];
    if(id)m_ids[i]=id;
    return m_ids[i];
}
void DirectoryLister::BuildView() {
    m_viewCount=0;
    if(m_readentries>WUMIIBO_MAX_ENTRIES)return;
    if(m_onlyFavorites||m_type>=0||m_series>=0){
        Draw_ClearFramebuffer();Draw_DrawString(5,24,COLOR_WHITE,"분류 확인 중...");Draw_FlushFramebuffer();
    }
    for(size_t i=0;i<m_readentries;++i){
        auto& entry=m_entries[i];
        if(entry.attributes&FS_ATTRIBUTE_DIRECTORY){m_view[m_viewCount++]=i;continue;}
        if(!KoreanSearch::Match((const char*)entry.name,m_query))continue;
        if(m_onlyFavorites||m_type>=0||m_series>=0){
            // Path hints avoid reading hundreds of BINs just to show favorites.
            // The actual ID is still verified for candidates.
            if(m_onlyFavorites&&!IsFavoriteHint(EntryHint(i)))continue;
            if((m_type>=0||m_series>=0)&&i%16==0){
                Draw_ClearFramebuffer();
                Draw_DrawFormattedString(5,24,COLOR_WHITE,"분류 확인 중: %u/%u",unsigned(i),unsigned(m_readentries));
                Draw_FlushFramebuffer();
            }
            const u64 id=EntryId(i);
            if(id==kBadId)continue;
            if(m_onlyFavorites&&!IsFavorite(id))continue;
            if(m_type>=0&&int((id>>32)&255)!=m_type)continue;
            if(m_series>=0&&int((id>>8)&255)!=m_series)continue;
        }
        m_view[m_viewCount++]=i;
    }
}
void DirectoryLister::Search(){
    char query[sizeof(m_query)];strcpy(query,m_query);
    bool latin=false;int selected=0;WaitRelease();Repeat input;
    while(true){
        Draw_ClearFramebuffer();
        Draw_DrawString(5,3,COLOR_TITLE,"검색: 초성 / 영문");
        Draw_DrawStringClipped(5,24,COLOR_WHITE,query);
        int count=latin?26:19;
        for(int i=0;i<count;++i){
            unsigned x=10+38*(i%8),y=52+27*(i/8);
            char ascii[2]={char('A'+i),0};
            if(i==selected)Draw_DrawCharacter(x-7,y+3,COLOR_TITLE,'>');
            Draw_DrawString(x,y,i==selected?COLOR_TITLE:COLOR_WHITE,latin?ascii:jamo[i]);
        }
        Draw_DrawString(5,168,COLOR_WHITE,"A 입력 X 지우기 Y 초기화");
        Draw_DrawString(5,186,COLOR_WHITE,"L 한글/영문  START 검색");
        Draw_DrawString(5,222,COLOR_TITLE,"B 취소");
        Draw_FlushFramebuffer();u32 k=input.Wait();
        if(k&BUTTON_B)break;
        if(k&BUTTON_START){strcpy(m_query,query);break;}
        if(k&BUTTON_L1){latin=!latin;selected=0;continue;}
        if(k&BUTTON_X){size_t n=strlen(query);if(n){--n;while(n&&((unsigned char)query[n]&0xc0)==0x80)--n;query[n]=0;}}
        if(k&BUTTON_Y)query[0]=0;
        if(k&BUTTON_A){char ascii[2]={char('A'+selected),0};const char* c=latin?ascii:jamo[selected];if(strlen(query)+strlen(c)<sizeof(query))strcat(query,c);}
        if(k&BUTTON_RIGHT)++selected;
        if(k&BUTTON_LEFT)--selected;
        if(k&BUTTON_UP)selected-=8;
        if(k&BUTTON_DOWN)selected+=8;
        selected=(selected%count+count)%count;
    }
    WaitRelease();
}
void DirectoryLister::Classify(){
    int type=m_type,ser=m_series,selected=0;WaitRelease();Repeat input;
    while(true){
        Draw_ClearFramebuffer();Draw_DrawString(5,3,COLOR_TITLE,"아미보 분류");
        Draw_DrawString(5,33,COLOR_WHITE,"종류:");
        Draw_DrawStringClipped(5,53,selected==0?COLOR_TITLE:COLOR_WHITE,types[type+1]);
        Draw_DrawString(5,85,COLOR_WHITE,"시리즈:");
        Draw_DrawStringClipped(5,105,selected==1?COLOR_TITLE:COLOR_WHITE,series[ser+1]);
        Draw_DrawString(5,150,COLOR_WHITE,"상하 항목  좌우 변경");
        Draw_DrawString(5,222,COLOR_TITLE,"A 적용  X 초기화  B 취소");
        Draw_FlushFramebuffer();u32 k=input.Wait();
        if(k&BUTTON_B)break;
        if(k&BUTTON_A){m_type=type;m_series=ser;break;}
        if(k&BUTTON_X){type=ser=-1;}
        if(k&(BUTTON_UP|BUTTON_DOWN))selected=1-selected;
        if(k&(BUTTON_LEFT|BUTTON_RIGHT)){
            const int step=(k&BUTTON_RIGHT)?1:-1;
            if(!selected)type=((type+1+step+4)%4)-1;
            else ser=((ser+1+step+24)%24)-1;
        }
    }
    WaitRelease();
}
Result DirectoryLister::ListEntries()
{
    m_selected=-1;
    if(m_readentries==0||m_readentries>WUMIIBO_MAX_ENTRIES)return -1;
    BuildView();
    int cursor=0; WaitRelease(); Repeat input;
    bool redraw=true, touching=false;
    int lastY=0, drag=0, velocity=0, momentum=0;
    unsigned idle=0;
    while(true){
        if(redraw){
            int page=cursor/NO_OF_AMIIBOS_PER_PAGE;
            Draw_ClearFramebuffer();
            Draw_DrawFormattedString(5,3,COLOR_TITLE,"아미보 %u/%u%s",unsigned(cursor+1),unsigned(m_viewCount),m_onlyFavorites?" *":"");
            for(int i=0;i<NO_OF_AMIIBOS_PER_PAGE&&page*NO_OF_AMIIBOS_PER_PAGE+i<(int)m_viewCount;++i){
                int pos=page*NO_OF_AMIIBOS_PER_PAGE+i;size_t entry=m_view[pos];auto& item=m_entries[entry];
                if(pos==cursor)Draw_DrawCharacter(5,23+18*i,COLOR_TITLE,'>');
                if(!(item.attributes&FS_ATTRIBUTE_DIRECTORY)&&IsFavoriteHint(EntryHint(entry)))Draw_DrawCharacter(13,23+18*i,COLOR_TITLE,'*');
                Draw_DrawStringClipped(20,20+18*i,(item.attributes&FS_ATTRIBUTE_DIRECTORY)?0x9492:COLOR_WHITE,(const char*)item.name);
            }
            Draw_DrawStringClipped(5,201,COLOR_TITLE,"X 즐겨찾기 Y 보기 L 분류");
            Draw_DrawStringClipped(5,221,COLOR_TITLE,"A 선택 B 취소 SELECT 검색");
            Draw_FlushFramebuffer();redraw=false;
        }
        svcSleepThread(10000000LL);
        u32 key=input.Poll();
        // HID shared-memory touch sampling; raw pad buttons remain independent.
        hidScanInput();touchPosition touch{};hidTouchRead(&touch);
        bool down=(hidKeysHeld()&KEY_TOUCH)&&touch.py<201;
        int movement=0;
        if(down){
            if(!touching){lastY=touch.py;drag=0;velocity=0;momentum=0;}
            else{int delta=lastY-int(touch.py);lastY=touch.py;drag+=delta;velocity=(velocity*2+delta*4)/3;movement=drag/18;drag%=18;}
            touching=true;idle=0;
        }else{
            if(touching){momentum=std::max(-60,std::min(60,velocity));touching=false;}
            if(momentum&&++idle%3==0){drag+=momentum;movement=drag/18;drag%=18;momentum=momentum*3/4;}
        }
        if(key)momentum=0;
        if(key&BUTTON_B)return -1;
        if(key&BUTTON_SELECT){Search();BuildView();cursor=0;redraw=true;continue;}
        if(key&BUTTON_L1){Classify();BuildView();cursor=0;redraw=true;continue;}
        if(key&BUTTON_Y){m_onlyFavorites=!m_onlyFavorites;BuildView();cursor=0;redraw=true;continue;}
        if(key&BUTTON_X){
            size_t entry=m_view[cursor];u64 id=EntryId(entry);
            if(!ToggleFavorite(id,EntryHint(entry)))Alert("즐겨찾기 저장 실패 또는 폴더입니다.");
            BuildView();cursor=std::min(cursor,int(m_viewCount)-1);redraw=true;continue;
        }
        if(key&BUTTON_A){
            m_selected=m_view[cursor];
            if(!(m_entries[m_selected].attributes&FS_ATTRIBUTE_DIRECTORY))return m_selected;
            char previous[WUMIIBO_PATH_BYTES];strcpy(previous,m_filename);
            if(m_selected==0){
                if(strcmp(m_filename,m_root)!=0){char* slash=strrchr(m_filename,'/');if(slash&&slash!=m_filename)*slash=0;}
            }else if(!ConstructFileLocation()){m_selected=-1;continue;}
            if(R_FAILED(PopulateEntries(m_filename))){
                if(R_FAILED(PopulateEntries(previous))){m_selected=-1;return -1;}
            }
            m_selected=-1;BuildView();cursor=0;redraw=true;continue;
        }
        if(key&BUTTON_DOWN)++movement;
        if(key&BUTTON_UP)--movement;
        if(key&BUTTON_LEFT)movement-=NO_OF_AMIIBOS_PER_PAGE;
        if(key&BUTTON_RIGHT)movement+=NO_OF_AMIIBOS_PER_PAGE;
        if(movement&&m_viewCount){int n=m_viewCount;cursor=(cursor+movement)%n;if(cursor<0)cursor+=n;redraw=true;}
    }
}

bool DirectoryLister::ConstructFileLocation()
{
    if(m_selected < 0 || m_selected >= (int)m_readentries) return false;
    const char *name = (const char*)m_entries[m_selected].name;
    if(strlen(m_filename) + 1 + strlen(name) >= sizeof(m_filename)) return false;
    strcat(m_filename, "/");
    strcat(m_filename, name);
    return true;
}
