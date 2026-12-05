#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>

// Shared CIA/CXI disk format. All integers are big endian. No ABI-dependent structs.
namespace SeriesCatalog {
constexpr char Magic[] = "WKRSER01";
constexpr char FileName[] = ".kr-series-v1";
constexpr size_t NameBytes = 81, RecordBytes = NameBytes + 8;
constexpr size_t HeaderBytes = 16, TrailerBytes = 8, MaxRecords = 511;
constexpr uint64_t Offset = 14695981039346656037ULL;
inline uint64_t Hash(uint64_t h, const unsigned char* p, size_t n) {
    for(size_t i=0;i<n;++i){h^=p[i];h*=1099511628211ULL;}
    return h;
}
inline uint64_t Read64(const unsigned char* p) {
    uint64_t v=0;for(size_t i=0;i<8;++i)v=(v<<8)|p[i];return v;
}
inline void Write64(unsigned char* p,uint64_t v) {
    for(size_t i=0;i<8;++i)p[i]=static_cast<unsigned char>(v>>(56-8*i));
}
inline bool ValidSize(uint64_t n) {
    return n>=HeaderBytes+TrailerBytes &&
        n<=HeaderBytes+TrailerBytes+MaxRecords*RecordBytes &&
        (n-HeaderBytes-TrailerBytes)%RecordBytes==0;
}
inline bool ValidRecord(const unsigned char* p) {
    const auto* end=static_cast<const unsigned char*>(memchr(p,0,NameBytes));
    if(!end||end-p<5||p[0]=='.'||memcmp(end-4,".bin",4)!=0)return false;
    for(const auto* q=p;q<end;++q)if(*q=='/'||*q=='\\')return false;
    for(const auto* q=end;q<p+NameBytes;++q)if(*q)return false;
    auto id=Read64(p+NameBytes);
    return id&&id!=~uint64_t(0);
}
inline bool Title(const char* path,uint64_t& id) {
    const char* p=strrchr(path,'/');if(!p||strlen(++p)!=16)return false;
    id=0;
    for(unsigned i=0;i<16;++i){
        char c=p[i];unsigned n=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:16;
        if(n>=16)return false;
        id=(id<<4)|n;
    }
    return id!=0;
}
}
