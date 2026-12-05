#pragma once
#include "KoreanSearch.h"
#include <cstring>
#include <cstddef>
namespace AmiiboIndex {
// Fold doubled Hangul initials into their ordinary 가나다 group.
inline int Group(const char* name){
    if(!name)return 40;
    uint32_t cp=KoreanSearch::Initial(KoreanSearch::Next(name));
    static constexpr int groups[]={0,0,1,2,2,3,4,5,5,6,6,7,8,8,9,10,11,12,13};
    for(int i=0;i<19;++i)if(cp==KoreanSearch::initials[i])return groups[i];
    if(cp>='a'&&cp<='z')cp-=32;
    if(cp>='A'&&cp<='Z')return 14+int(cp-'A');
    return 40;
}
inline constexpr const char* korean[]={"ㄱ","ㄴ","ㄷ","ㄹ","ㅁ","ㅂ","ㅅ","ㅇ","ㅈ","ㅊ","ㅋ","ㅌ","ㅍ","ㅎ"};
inline constexpr const char* english[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z"};
inline int Rows(int page){return page==0?14:page==1?13:14;}
inline int Key(int page,int row){return page==0?row:page==1?14+row:27+row;}
inline const char* Label(int key){return key<14?korean[key]:key<40?english[key-14]:"#";}
inline int Hit(int page,int x,int y){return x>=280&&x<320&&y>=20&&y<20+13*Rows(page)?Key(page,(y-20)/13):-1;}
inline bool Header(int x,int y){return x>=280&&x<320&&y>=0&&y<20;}
inline const char* PageLabel(int page){return page==0?"KR":page==1?"A-M":"N-Z";}
inline bool Hex(char c){return(c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f');}
inline void DisplayName(const char* raw,char* out,size_t size){
    if(!size)return;
    size_t n=strlen(raw);
    if(n>=4&&strcmp(raw+n-4,".bin")==0)n-=4;
    if(n>=19&&raw[n-1]==']'){
        size_t start=n-1;
        while(start&&raw[start]!='[')--start;
        if(start>0&&raw[start-1]==' '&&n-start>=18){
            bool ok=true;
            for(size_t i=1;i<=16;++i)if(!Hex(raw[start+i]))ok=false;
            size_t end=start+17;
            if(end!=n-1){
                if(raw[end++]!='-'||end>=n-1)ok=false;
                for(;end<n-1;++end)if(raw[end]<'0'||raw[end]>'9')ok=false;
            }
            if(ok)n=start-1;
        }
    }
    if(n>=size){n=size-1;while(n&&(static_cast<unsigned char>(raw[n])&0xc0)==0x80)--n;}
    memcpy(out,raw,n);out[n]=0;
}
// Hide the reviewed incompatible Mario-series Daisy in New Leaf when
// its cached ID is available. Never delete user BINs.
inline bool Excluded(uint64_t title,uint64_t id){
    if(id!=0x0013000002660102ULL)return false;
    switch(title){case 0x0004000000086300ULL:case 0x0004000000086400ULL:case 0x0004000000086200ULL:case 0x0004000000198F00ULL:case 0x0004000000198D00ULL:case 0x0004000000199000ULL:case 0x0004000000198E00ULL:case 0x0004000000086500ULL:return true;default:return false;}
}
inline int Series(uint64_t id){if(!id||id==~uint64_t(0))return 256;return int((id>>8)&255);}
inline const char* SeriesName(int id){
    static constexpr const char* labels[]={"슈퍼 스매시브라더스","슈퍼 마리오","치비로보","요시 울리 월드","스플래툰","동물의 숲","8비트 마리오","스카이랜더스","08","젤다의 전설","셔블 나이트","0B","별의 커비","포켓몬스터","마리오 스포츠 슈퍼스타즈","몬스터헌터","박스보이!","피크민","파이어 엠블렘","메트로이드","기타","록맨","디아블로"};
    return id>=0&&id<23?labels[id]:"기타 파일";
}
}
