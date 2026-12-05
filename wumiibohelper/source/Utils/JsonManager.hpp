#pragma once
#include <vector>
#include <map>
#include <utility>
#include <string>

namespace Utils{
    class JsonManager{
        public:
            void operator=(const JsonManager &) = delete;
            void ReadGamesIDJson();
            void ReadAmiibosJson();
            void PopulateAmiiboMap(const uint64_t *tids, size_t count);
            uint64_t *GetCompatibleTitles();
            auto GetCompatibleTitlesCount() { return m_amiibomap.size(); };
            auto GetNumberofCompatibleAmiibos(uint64_t tid) { return m_amiibomap[tid].size(); };
            auto& GetAmiibosForTitles(uint64_t tid) { return m_amiibomap[tid]; };
            const auto& GetKoreanTitles() const {return m_titles;}
            uint32_t GetDatabaseVersion() const {return m_dbversion;}
            std::string ParseAndGetLatest(const std::vector<uint8_t> &data);
        private:
            std::map<uint64_t,std::string> m_titles;
            uint32_t m_dbversion=0;
            std::map<uint64_t, std::vector<std::pair<std::string, std::string>>> m_amiibomap;
            uint64_t *m_compatibletids = nullptr;
    };
}