#include "JsonManager.hpp"
#include "ArduinoJson.h"
#include "../KoreanNames.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

// Prefer a valid local cache; fall back to the audited bundled database.
static uint8_t* ReadDatabase(const char* cached, const char* bundled) {
    const char* paths[] = {cached, bundled};
    for (const char* path : paths) {
        FILE* file = fopen(path, "rb");
        if (!file) continue;
        if (fseek(file, 0, SEEK_END) != 0) { fclose(file); continue; }
        long size = ftell(file);
        if (size <= 0 || size > 2 * 1024 * 1024 || fseek(file, 0, SEEK_SET) != 0) {
            fclose(file); continue;
        }
        uint8_t* data = new uint8_t[size + 1]();
        const size_t n = fread(data, 1, size, file);
        fclose(file);
        if (n == static_cast<size_t>(size)) {
            DynamicJsonDocument check(1024 * 1024);
            if (!deserializeJson(check, (const char*)data, n) && check.is<JsonObject>()) {
                FILE* log = fopen("/3ds/wumiibo/database-scan.txt", "a");
                if (log) { fprintf(log, "%s: %ld bytes\n", path, size); fclose(log); }
                return data;
            }
        }
        delete[] data;
    }
    return nullptr;
}

void Utils::JsonManager::ReadGamesIDJson(){
    if (!m_gamesidjsondata) m_gamesidjsondata = ReadDatabase("/3ds/wumiibo/gameids.json", "romfs:/gameids.json");
}

void Utils::JsonManager::ReadAmiibosJson(){
    if (!m_amiibosjsondata) m_amiibosjsondata = ReadDatabase("/3ds/wumiibo/amiibos.json", "romfs:/amiibos.json");
}

void Utils::JsonManager::PopulateAmiiboMap(const uint64_t *tids, size_t count){
    DynamicJsonDocument doc1(1 * 1024 * 1024);
    DynamicJsonDocument doc2(1 * 1024 * 1024);
    if (!m_gamesidjsondata || !m_amiibosjsondata) return;
    if (deserializeJson(doc1, m_gamesidjsondata) || deserializeJson(doc2, m_amiibosjsondata)) return;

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
            const char* rawId = ids.as<const char*>();
            if (!rawId || strlen(rawId) != 18 || strncmp(rawId, "0x", 2) != 0) continue;
            char* tail = nullptr;
            uint64_t id = strtoull(rawId, &tail, 16);
            if (!tail || *tail) continue;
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
                    if (!vec.empty()) m_amiibomap[id] = std::move(vec);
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