#include "JsonManager.hpp"
#include "ArduinoJson.h"
#include "../KoreanNames.hpp"
#include <algorithm>

void Utils::JsonManager::ReadGamesIDJson(){
    if(m_gamesidjsondata) return;
    FILE *file = fopen("/3ds/wumiibo/gameids.json", "rb");
    if(!file) /* fallback to romfs jsons */
        file = fopen("romfs:/gameids.json", "rb");
    int size = 0;
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, 0);
    m_gamesidjsondata = new uint8_t[size + 1]();
    fread(m_gamesidjsondata, 1, size, file);
    fclose(file);
}

void Utils::JsonManager::ReadAmiibosJson(){
    if(m_amiibosjsondata) return;
    FILE *file = fopen("/3ds/wumiibo/amiibos.json", "rb");
    if(!file) /* fallback to romfs jsons */
        file = fopen("romfs:/amiibos.json", "rb");
    int size = 0;
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, 0);
    m_amiibosjsondata = new uint8_t[size + 1]();
    fread(m_amiibosjsondata, 1, size, file);
    fclose(file);
}

void Utils::JsonManager::PopulateAmiiboMap(const uint64_t *tids, size_t count){
    DynamicJsonDocument doc1(1 * 1024 * 1024);
    DynamicJsonDocument doc2(1 * 1024 * 1024);
    deserializeJson(doc1, m_gamesidjsondata);
    deserializeJson(doc2, m_amiibosjsondata);

    // Preserve verified Korean aliases even when an older cached list is loaded.
    struct KoreanAlias { const char* game; const char* id; };
    static const KoreanAlias koreanAliases[] = {
        {"animal-crossing-new-leaf", "0x0004000000086500"},
        {"fire-emblem-fates", "0x0004000000188E00"},
        {"kirby-s-extra-epic-yarn", "0x00040000001D7500"},
    };
    for (const auto& alias : koreanAliases) {
        JsonArray ids = doc1[alias.game].as<JsonArray>();
        if (ids.isNull()) continue;
        bool found = false;
        for (JsonVariant entry : ids) {
            const char* value = entry.as<const char*>();
            if (value && strtoull(value, nullptr, 16) == strtoull(alias.id, nullptr, 16)) found = true;
        }
        if (!found) ids.add(alias.id);
    }
    JsonObject object = doc1.as<JsonObject>();
    for (JsonPair x : object){
        JsonArray y = x.value().as<JsonArray>();
        for(JsonVariant ids : y){
            uint64_t id = strtoll(ids.as<char*>(), NULL, 16);
            for(int i = 0; i < (int)count; i++){
                if(tids[i] == id){
                    JsonArray amiibos = doc2[x.key().c_str()];
                    std::vector <std::pair<std::string, std::string>> vec;
                    for(int j = 0; j < (int)amiibos.size(); j++)
                        {
                        const char* name = amiibos[j][0].as<const char*>();
                        const char* amiiboId = amiibos[j][1].as<const char*>();
                        if (name && amiiboId) {
                            std::string normalizedId = amiiboId;
                            if (normalizedId.compare(0, 4, "0x0x") == 0) normalizedId.erase(0, 2);
                            std::transform(normalizedId.begin(), normalizedId.end(), normalizedId.begin(), [](unsigned char c) { return c >= 'A' && c <= 'F' ? c + ('a' - 'A') : c; });
                            if (normalizedId.size() == 18 && normalizedId.compare(0, 2, "0x") == 0 && normalizedId.find_first_not_of("0123456789abcdef", 2) == std::string::npos)
                                vec.emplace_back(KoreanNames::lookup(name, normalizedId), normalizedId);
                        }
                    }
                    std::stable_sort(vec.begin(), vec.end(), [](const auto& a, const auto& b) {
                        const bool ak = !a.first.empty() && (unsigned char)a.first[0] >= 0x80;
                        const bool bk = !b.first.empty() && (unsigned char)b.first[0] >= 0x80;
                        return ak != bk ? ak : a.first < b.first;
                    });
                    m_amiibomap[id] = vec;
                    break;
                }
            }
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