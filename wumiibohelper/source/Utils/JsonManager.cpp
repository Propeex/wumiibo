#include "JsonManager.hpp"
#include "ArduinoJson.h"
#include "UpdateManager.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>

void Utils::JsonManager::ReadGamesIDJson(){}
void Utils::JsonManager::ReadAmiibosJson(){}
void Utils::JsonManager::PopulateAmiiboMap(const uint64_t *tids,size_t count){
    DynamicJsonDocument doc(2*1024*1024);uint32_t version=0;int slot=-1;
    m_amiibomap.clear();m_titles.clear();delete[] m_compatibletids;m_compatibletids=nullptr;
    if(!Updates::LoadDb(doc,version,slot))return;
    m_dbversion=version;
    auto titles=doc["titles"].as<JsonObject>();
    for(JsonPair p:titles)m_titles[strtoull(p.key().c_str(),nullptr,16)]=p.value().as<const char*>();
    auto games=doc["gameids"].as<JsonObject>();
    auto names=doc["names"].as<JsonObject>();
    auto amiibos=doc["amiibos"].as<JsonObject>();
    for(JsonPair game:games){
        auto compatible=amiibos[game.key().c_str()].as<JsonArray>();
        if(compatible.size()==0)continue;
        for(JsonVariant id:game.value().as<JsonArray>()){
            uint64_t tid=strtoull(id.as<const char*>(),nullptr,16);
            if(!count||std::find(tids,tids+count,tid)==tids+count)continue;
            auto& vec=m_amiibomap[tid];
            for(JsonVariant item:compatible){
                std::string aid=item[1].as<const char*>();
                std::transform(aid.begin(),aid.end(),aid.begin(),[](char c){return c>='A'&&c<='F'?c+32:c;});
                const char* ko=names[aid.c_str()].as<const char*>();
                vec.emplace_back(ko?ko:item[0].as<const char*>(),aid);
            }
            std::stable_sort(vec.begin(),vec.end(),[](const auto& a,const auto& b){
                const bool ak=!a.first.empty()&&(unsigned char)a.first[0]>=0x80;
                const bool bk=!b.first.empty()&&(unsigned char)b.first[0]>=0x80;
                return ak!=bk?ak:a.first<b.first;
            });
        }
    }
}
uint64_t *Utils::JsonManager::GetCompatibleTitles(){
    if(m_compatibletids != nullptr) return m_compatibletids;
    m_compatibletids = new uint64_t[m_amiibomap.size()];
    int i = 0;
    for(auto it = m_amiibomap.begin(); it != m_amiibomap.end(); it++, i++)
        m_compatibletids[i] = it->first;
    return m_compatibletids;
}

std::string Utils::JsonManager::ParseAndGetLatest(const std::vector<uint8_t> &data){
    DynamicJsonDocument doc(1 * 1024 * 1024);
    deserializeJson(doc, (const char*)data.data(), data.size());
    std::string url = doc["assets"][0]["browser_download_url"];
    return url;
}