#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <sstream>
namespace Utils::Images {
struct Entry {std::string name,hash;uint64_t size=0,offset=0;};
inline bool Hex(const std::string& s,size_t length){
    return s.size()==length&&s.find_first_not_of("0123456789abcdef")==std::string::npos;
}
inline bool Name(const std::string& s){return s.size()==20&&s.substr(16)==".t3x"&&Hex(s.substr(0,16),16);}
inline bool AllPresent(const std::vector<Entry>& rows,const std::set<std::string>& names){
    if(names.size()<rows.size())return false;
    for(const auto& e:rows)if(!names.count(e.name))return false;
    return true;
}
inline bool Parse(const std::string& data,std::string& ref,std::vector<Entry>& rows){
    if(data.size()>256*1024)return false;
    std::istringstream in(data);
    std::string magic;
    if(!(in>>magic>>ref)||magic!="WKRIMG1"||!Hex(ref,40))return false;
    rows.clear();std::set<std::string> seen;
    for(;;){
        Entry e;
        if(!(in>>e.name)){if(in.eof())break;return false;}
        if(!(in>>e.size>>e.hash>>e.offset)||!Name(e.name)||!Hex(e.hash,64)||!e.size||e.size>1024*1024||
           e.offset>28967872ULL||e.size>28967872ULL-e.offset||!seen.insert(e.name).second||rows.size()>=2048)return false;
        rows.push_back(e);
    }
    return !rows.empty();
}
}
