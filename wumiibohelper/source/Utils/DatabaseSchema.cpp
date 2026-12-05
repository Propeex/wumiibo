#include "DatabaseSchema.hpp"
#include <cstring>
#include <cstdlib>
#include <set>
namespace Utils::Updates {
namespace {
bool Id(const char* s,size_t n,bool prefix){
    if(!s||strlen(s)!=n)return false;
    size_t i=0;if(prefix){if(s[0]!='0'||s[1]!='x')return false;i=2;}
    for(;i<n;++i)if(!strchr("0123456789abcdefABCDEF",s[i]))return false;
    return true;
}
bool Name(const char* s){return s&&*s&&strlen(s)<=160;}

}
bool ValidateDb(const std::string& data,DynamicJsonDocument& doc,uint32_t& version){
    if(data.empty()||data.size()>kDbMax)return false;
    doc.clear();
    if(deserializeJson(doc,data.c_str(),data.size())||!doc.is<JsonObject>()||doc["schema"].as<int>()!=1||!doc["version"].is<uint32_t>())return false;
    version=doc["version"].as<uint32_t>();if(!version)return false;
    auto games=doc["gameids"].as<JsonObject>();auto amiibos=doc["amiibos"].as<JsonObject>();
    auto names=doc["names"].as<JsonObject>();auto titles=doc["titles"].as<JsonObject>();
    if(games.isNull()||amiibos.isNull()||names.isNull()||titles.isNull()||games.size()==0||games.size()>256||amiibos.size()!=games.size())return false;
    std::set<uint64_t> seenTitles,seenAmiibos;
    for(JsonPair p:games){
        auto rows=p.value().as<JsonArray>();auto entries=amiibos[p.key().c_str()].as<JsonArray>();
        if(rows.isNull()||rows.size()==0||entries.isNull()||entries.size()==0||entries.size()>8192)return false;
        for(JsonVariant x:rows){const char* id=x.as<const char*>();if(!Id(id,18,true))return false;uint64_t num=strtoull(id,nullptr,16);if((num>>32)!=0x00040000||!seenTitles.insert(num).second)return false;}
        std::set<uint64_t> local;
        for(JsonVariant x:entries){auto row=x.as<JsonArray>();const char* id=row[1].as<const char*>();if(row.size()!=2||!Name(row[0].as<const char*>())||!Id(id,18,true))return false;uint64_t n=strtoull(id,nullptr,16);if(!n||!local.insert(n).second)return false;seenAmiibos.insert(n);}
    }
    for(JsonPair p:names)if(!Id(p.key().c_str(),18,true)||!Name(p.value().as<const char*>())||!seenAmiibos.count(strtoull(p.key().c_str(),nullptr,16)))return false;
    for(JsonPair p:titles)if(!Id(p.key().c_str(),16,false)||!Name(p.value().as<const char*>())||!seenTitles.count(strtoull(p.key().c_str(),nullptr,16)))return false;
    return true;
}

}
