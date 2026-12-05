#include "DirectoryLister.h"
#include <cstring>
#include <algorithm>
#include <cstdio>
#include "KoreanSearch.h"
#include "AmiiboIndex.h"
#include "SeriesCatalog.h"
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
    // Only the HID menu thread enumerates directories. Static bounded
    // buffer avoids its 8 KiB stack and cuts SD IPC calls by up to 16x.
    static FS_DirectoryEntry batch[16];
    u32 count;
    const size_t prefix=strlen(m_filename)+1;
    while(m_readentries < WUMIIBO_MAX_ENTRIES) {
        ret = FSDIR_Read(m_fshandle, &count, 16, batch);
        if(R_FAILED(ret) || count == 0) break;
        if(count>16){ret=-1;break;}
        for(u32 j=0;j<count&&m_readentries<WUMIIBO_MAX_ENTRIES;++j){
        const auto& entry=batch[j];
        u8 utf8name[sizeof(m_entries[0].name)] = {};
        ssize_t len = utf16_to_utf8(utf8name, entry.name, sizeof(utf8name) - 1);
        if(len <= 0 || static_cast<size_t>(len) >= sizeof(utf8name)) continue;
        utf8name[len] = 0;
        // Filter non-amiibo files; prevent silently opening truncated paths.
        if(utf8name[0] == '.') continue; // internal registry and favorite metadata
        const bool dir = entry.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(!dir && (len < 4 || strcmp((const char*)utf8name + len - 4, ".bin") != 0)) continue;
        if(prefix + len >= sizeof(m_filename)) continue;
        auto &item = m_entries[m_readentries++];
        memset(&item, 0, sizeof(item));
        memcpy(item.name, utf8name, len + 1);
        item.attributes = entry.attributes;
        item.group=AmiiboIndex::Group((const char*)item.name);
        }
    }
    FSDIR_Close(m_fshandle);
    FSUSER_CloseArchive(m_archive);
    if(R_FAILED(ret)) return ret;
    std::sort(m_entries + 1, m_entries + m_readentries, [](const DirectoryLister_Filename& a, const DirectoryLister_Filename& b) {
        bool ad = a.attributes & FS_ATTRIBUTE_DIRECTORY, bd = b.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(ad != bd) return ad;
        int ak=a.group,bk=b.group;
        if(ak!=bk)return ak<bk;
        return strcmp((const char*)a.name, (const char*)b.name) < 0;
    });
    return 0;
}

namespace {
constexpr u32 kMagic = 0x3246564b;
const char* const jamo[] = {"ㄱ","ㄲ","ㄴ","ㄷ","ㄸ","ㄹ","ㅁ","ㅂ","ㅃ","ㅅ","ㅆ","ㅇ","ㅈ","ㅉ","ㅊ","ㅋ","ㅌ","ㅍ","ㅎ"};
constexpr u64 kBadId = ~u64(0);
void WaitRelease() { while(getKeysPressed() & 0xfff) svcSleepThread(10000000LL); }
struct Repeat {
    u32 old = 0, dir = 0, blocked = getKeysPressed() & 0xfff;
    unsigned ticks = 0;
    u32 Poll() {
        const u32 raw = getKeysPressed() & 0xfff;
        blocked &= raw;
        const u32 held = raw & ~blocked;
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
    m_onlyFavorites=false; m_query[0]=0; m_series=-1;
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
void DirectoryLister::IndexEntries(){
    // The paused game never scans BINs for classification. Unknown entries remain
    // selectable through "기타 파일"; only an explicit selection may read a BIN.
    using namespace SeriesCatalog;
    memset(m_ids,0,sizeof(m_ids));
    if(strcmp(m_filename,m_root)!=0)return;
    uint64_t title=0;
    if(!Title(m_filename,title))return;
    char name[WUMIIBO_PATH_BYTES];
    if(snprintf(name,sizeof(name),"%s/%s",m_filename,FileName)>=(int)sizeof(name))return;
    u16 storage[WUMIIBO_PATH_BYTES];FS_Path path;
    if(!MakeUtf8Path(name,storage,path))return;
    Handle f=0;
    if(R_FAILED(FSUSER_OpenFileDirectly(&f,ARCHIVE_SDMC,fsMakePath(PATH_EMPTY,NULL),path,FS_OPEN_READ,0)))return;
    u64 size=0;u32 n=0;
    unsigned char head[HeaderBytes],trailer[TrailerBytes];
    static unsigned char block[RecordBytes*64];
    bool ok=R_SUCCEEDED(FSFILE_GetSize(f,&size))&&ValidSize(size);
    if(ok)ok=R_SUCCEEDED(FSFILE_Read(f,&n,0,head,sizeof(head)))&&n==sizeof(head)&&
       memcmp(head,Magic,8)==0&&Read64(head+8)==title;
    uint64_t hash=ok?Hash(Offset,head,sizeof(head)):0;
    for(u64 pos=HeaderBytes;ok&&pos<size-TrailerBytes;){
        const u32 len=static_cast<u32>(std::min<u64>(sizeof(block),size-TrailerBytes-pos));
        ok=R_SUCCEEDED(FSFILE_Read(f,&n,pos,block,len))&&n==len;
        if(!ok)break;
        hash=Hash(hash,block,len);
        for(u32 off=0;off<len;off+=RecordBytes){
            const auto* p=block+off;
            if(!ValidRecord(p)){ok=false;break;}
            const char* target=reinterpret_cast<const char*>(p);
            const int group=AmiiboIndex::Group(target);
            auto end=m_entries+m_readentries;
            auto item=std::lower_bound(m_entries+1,end,target,[group](const DirectoryLister_Filename& e,const char* name){
                if(e.attributes&FS_ATTRIBUTE_DIRECTORY)return true;
                const int g=e.group;
                return g!=group?g<group:strcmp(reinterpret_cast<const char*>(e.name),name)<0;
            });
            if(item!=end&&!(item->attributes&FS_ATTRIBUTE_DIRECTORY)&&strcmp(reinterpret_cast<const char*>(item->name),target)==0){
                const size_t i=item-m_entries;
                if(m_ids[i])ok=false;
                m_ids[i]=Read64(p+NameBytes);
            }
            if(!ok)break;
        }
        pos+=len;
    }
    if(ok)ok=R_SUCCEEDED(FSFILE_Read(f,&n,size-TrailerBytes,trailer,sizeof(trailer)))&&n==sizeof(trailer)&&Read64(trailer)==hash;
    if(R_FAILED(FSFILE_Close(f)))ok=false;
    if(!ok)memset(m_ids,0,sizeof(m_ids));
}
void DirectoryLister::BuildView(){
    m_viewCount=0;
    std::fill(m_jump,m_jump+41,-1);
    if(m_readentries>WUMIIBO_MAX_ENTRIES)return;
    uint64_t title=0;SeriesCatalog::Title(m_root,title);
    for(size_t i=1;i<m_readentries;++i){
        auto& e=m_entries[i];
        if(e.attributes&FS_ATTRIBUTE_DIRECTORY){
            if(m_series==256&&!m_onlyFavorites)m_view[m_viewCount++]=i;
            continue;
        }
        auto id=m_ids[i];
        if(AmiiboIndex::Excluded(title,id))continue;
        int s=AmiiboIndex::Series(id);
        if(s>=23)s=256;
        if(m_onlyFavorites){if(!IsFavorite(id)&&!((!id||id==kBadId)&&IsFavoriteHint(EntryHint(i))))continue;}
        else if(m_series>=0&&s!=m_series&&strcmp(m_filename,m_root)==0)continue;
        if(m_query[0]){
            char name[sizeof(e.name)];AmiiboIndex::DisplayName((const char*)e.name,name,sizeof(name));
            if(!KoreanSearch::Match(name,m_query))continue;
        }
        if(m_jump[e.group]<0)m_jump[e.group]=int(m_viewCount);
        m_view[m_viewCount++]=i;
    }
}
int DirectoryLister::Jump(int group) const{
    return group>=0&&group<41?m_jump[group]:-1;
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
int DirectoryLister::ChooseSeries(){
    // -2: favorites, -3: cancel. No file rename or new BIN.
    bool seen[257]{};
    uint64_t title=0;SeriesCatalog::Title(m_root,title);
    for(size_t i=1;i<m_readentries;++i){
        if(AmiiboIndex::Excluded(title,m_ids[i]))continue;
        int s=AmiiboIndex::Series(m_ids[i]);if(s>=23)s=256;
        seen[s]=true;
    }
    int folders[25],count=0,cursor=0;
    folders[count++]=-2;
    for(int i=0;i<23;++i)if(seen[i])folders[count++]=i;
    if(seen[256])folders[count++]=256;
    if(!m_favorites.count&&count>1)cursor=1;
    Repeat input;
    for(;;){
        Draw_ClearFramebuffer();
        Draw_DrawString(5,3,COLOR_TITLE,"아미보 시리즈 선택");
        int start=(cursor/10)*10;
        for(int i=start;i<count&&i<start+10;++i){
            int y=20+(i-start)*18;
            if(i==cursor)Draw_DrawCharacter(5,y+3,COLOR_TITLE,'>');
            Draw_DrawStringClipped(20,y,i==cursor?COLOR_TITLE:COLOR_WHITE,folders[i]==-2?"즐겨찾기":AmiiboIndex::SeriesName(folders[i]));
        }
        Draw_DrawString(5,221,COLOR_TITLE,"A 열기  B 취소");
        Draw_FlushFramebuffer();
        u32 k=input.Wait();
        if(k&BUTTON_B)return -3;
        if(k&BUTTON_A){WaitRelease();return folders[cursor];}
        int delta=0;if(k&BUTTON_DOWN)++delta;if(k&BUTTON_UP)--delta;
        if(k&BUTTON_LEFT)delta-=10;if(k&BUTTON_RIGHT)delta+=10;
        cursor=(cursor+delta)%count;if(cursor<0)cursor+=count;
    }
}
Result DirectoryLister::ListEntries(){
    m_selected=-1;
    if(m_readentries==0||m_readentries>WUMIIBO_MAX_ENTRIES)return -1;
    IndexEntries();
    // A game with a single classified series opens the amiibo list directly.
    // B still returns to the full series/favorites menu.
    int direct=-1;
    if(strcmp(m_filename,m_root)==0&&strcmp(m_root,"/wumiibo")!=0){
        int candidate=-1;uint64_t title=0;SeriesCatalog::Title(m_root,title);
        for(size_t i=1;i<m_readentries;++i){
            if(AmiiboIndex::Excluded(title,m_ids[i]))continue;
            const int s=(m_entries[i].attributes&FS_ATTRIBUTE_DIRECTORY)?256:AmiiboIndex::Series(m_ids[i]);
            if(s>=23||(candidate>=0&&candidate!=s)){candidate=-1;break;}
            candidate=s;
        }
        direct=candidate;
    }
    for(;;){
        int folder=direct>=0?direct:ChooseSeries();direct=-1;if(folder==-3)return -1;
        m_onlyFavorites=folder==-2;m_series=m_onlyFavorites?-1:folder;m_query[0]=0;
        BuildView();
        int cursor=0,indexPage=0;Repeat input;
        bool redraw=true,touching=false;
        while(true){
            if(redraw){
                Draw_ClearFramebuffer();
                Draw_DrawStringBounded(5,2,COLOR_TITLE,m_onlyFavorites?"즐겨찾기":AmiiboIndex::SeriesName(m_series),278);
                const int start=(cursor/NO_OF_AMIIBOS_PER_PAGE)*NO_OF_AMIIBOS_PER_PAGE;
                for(int i=start;i<(int)m_viewCount&&i<start+NO_OF_AMIIBOS_PER_PAGE;++i){
                    size_t entry=m_view[i];auto& item=m_entries[entry];int y=20+(i-start)*18;
                    if(i==cursor)Draw_DrawCharacter(5,y+3,COLOR_TITLE,'>');
                    if(IsFavorite(m_ids[entry]))Draw_DrawCharacter(13,y+3,COLOR_TITLE,'*');
                    char name[sizeof(item.name)];
                    if(item.attributes&FS_ATTRIBUTE_DIRECTORY)strcpy(name,(const char*)item.name);
                    else AmiiboIndex::DisplayName((const char*)item.name,name,sizeof(name));
                    Draw_DrawStringBounded(20,y,COLOR_WHITE,name,278);
                }
                if(!m_viewCount)Draw_DrawString(5,45,COLOR_WHITE,"검색 결과 없음");
                Draw_DrawSmallString(indexPage==0?294:291,3,COLOR_TITLE,AmiiboIndex::PageLabel(indexPage));
                for(int r=0;r<AmiiboIndex::Rows(indexPage);++r){
                    int g=AmiiboIndex::Key(indexPage,r);
                    const u32 color=Jump(g)>=0?COLOR_WHITE:0x7bef;
                    if(g<14)Draw_DrawIndexGlyph(295,21+13*r,color,g);
                    else Draw_DrawSmallString(297,20+13*r,color,AmiiboIndex::Label(g));
                }
                Draw_DrawStringClipped(5,201,COLOR_TITLE,"A 선택 B 뒤로 X 즐겨찾기");
                Draw_DrawStringClipped(5,221,COLOR_TITLE,"SELECT 검색 Y 초기화 R 목차");
                Draw_FlushFramebuffer();redraw=false;
            }
            svcSleepThread(10000000LL);u32 key=input.Poll();
            hidScanInput();touchPosition t{};hidTouchRead(&t);
            bool held=hidKeysHeld()&KEY_TOUCH;
            if((held&&!touching&&AmiiboIndex::Header(t.px,t.py))||(key&BUTTON_R1)){indexPage=(indexPage+1)%3;redraw=true;}
            if(held){
                int g=AmiiboIndex::Hit(indexPage,t.px,t.py),jump=g>=0?Jump(g):-1;
                if(jump>=0&&jump!=cursor){cursor=jump;redraw=true;}
            }
            touching=held;
            if(key&BUTTON_B){
                if(strcmp(m_filename,m_root)!=0){
                    char parent[WUMIIBO_PATH_BYTES];strcpy(parent,m_filename);
                    char* slash=strrchr(parent,'/');if(slash&&slash!=parent)*slash=0;
                    if(R_FAILED(PopulateEntries(parent)))return -1;
                    IndexEntries();BuildView();cursor=0;redraw=true;continue;
                }
                break;
            }
            if(key&BUTTON_SELECT){Search();BuildView();cursor=0;redraw=true;continue;}
            if(key&BUTTON_Y){m_query[0]=0;BuildView();cursor=0;redraw=true;continue;}
            if(!m_viewCount)continue;
            if(key&BUTTON_X){
                size_t entry=m_view[cursor];m_ids[entry]=0;u64 id=EntryId(entry);
                if(!ToggleFavorite(id,EntryHint(entry)))Alert("즐겨찾기 저장 실패 또는 폴더입니다.");
                BuildView();cursor=std::max(0,std::min(cursor,int(m_viewCount)-1));redraw=true;continue;
            }
            if(key&BUTTON_A){
                m_selected=m_view[cursor];
                if(!(m_entries[m_selected].attributes&FS_ATTRIBUTE_DIRECTORY))return m_selected;
                char previous[WUMIIBO_PATH_BYTES];strcpy(previous,m_filename);
                if(!ConstructFileLocation()){m_selected=-1;continue;}
                if(R_FAILED(PopulateEntries(m_filename))&&R_FAILED(PopulateEntries(previous)))return -1;
                IndexEntries();m_selected=-1;BuildView();cursor=0;redraw=true;continue;
            }
            int delta=0;if(key&BUTTON_DOWN)++delta;if(key&BUTTON_UP)--delta;
            if(key&BUTTON_LEFT)delta-=NO_OF_AMIIBOS_PER_PAGE;if(key&BUTTON_RIGHT)delta+=NO_OF_AMIIBOS_PER_PAGE;
            if(delta){int n=m_viewCount;cursor=(cursor+delta)%n;if(cursor<0)cursor+=n;redraw=true;}
        }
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
