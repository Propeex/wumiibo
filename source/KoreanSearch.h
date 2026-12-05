#pragma once
#include <cstdint>
#include <cstddef>
// Allocation-free UTF-8 substring matching with Hangul initial consonants.
// Full syllables match exactly; compatibility/modern leading jamo match initials.
namespace KoreanSearch {
inline constexpr uint32_t initials[] = {0x3131,0x3132,0x3134,0x3137,0x3138,0x3139,0x3141,0x3142,0x3143,0x3145,0x3146,0x3147,0x3148,0x3149,0x314a,0x314b,0x314c,0x314d,0x314e};
inline uint32_t Next(const char*& p) {
    uint32_t c = static_cast<unsigned char>(*p);
    if (!c) return 0;
    ++p;
    if (c < 0x80) return c;
    unsigned n = c >= 0xf0 && c <= 0xf4 ? 3 : c >= 0xe0 && c <= 0xef ? 2 : c >= 0xc2 && c <= 0xdf ? 1 : 0;
    if (!n) return 0xfffd;
    c &= (1u << (6-n))-1;
    for (unsigned i=0;i<n;++i) {
        auto b=static_cast<unsigned char>(*p);
        if ((b&0xc0)!=0x80) return 0xfffd;
        ++p; c=(c<<6)|(b&63);
    }
    return c;
}
inline uint32_t Initial(uint32_t c) {
    if(c>=0xac00 && c<=0xd7a3) return initials[(c-0xac00)/588];
    if(c>=0x1100 && c<=0x1112) return initials[c-0x1100];
    return c;
}
inline bool Equal(uint32_t name, uint32_t query) {
    if (query>=0x1100 && query<=0x1112) query=Initial(query);
    for (auto initial: initials) if(query==initial) return Initial(name)==query;
    if(name>='A' && name<='Z') name+=32;
    if(query>='A' && query<='Z') query+=32;
    return name==query;
}
inline bool Match(const char* name, const char* query) {
    if (!query || !*query) return true;
    if (!name) return false;
    for(const char* start=name;*start;Next(start)){
        const char* n=start;const char* q=query;
        bool ok=true;
        while(*q){if(!*n || !Equal(Next(n),Next(q))){ok=false;break;}}
        if(ok)return true;
    }
    return false;
}
}
