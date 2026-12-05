#pragma once
#include <vector>
#include <string>
#include <map>
#include <3ds.h>
#include <citro3d.h>
#include <citro2d.h>

namespace Utils{
    class TitleManager{
        public:
            void operator=(const TitleManager &) = delete;
            void PopulateTitleList();
            uint64_t *GetTitleList(){ return m_titles; };
            auto GetSize(){ return m_count; };
            void PopulateIcons(uint64_t *titles, uint32_t count, const std::map<uint64_t,std::string>& koreanTitles);
            auto& GetTitleDescription(){ return m_descvector; };
            void ConvertIconsToC2DImage(std::vector<C2D_Image> &images, std::vector<C3D_Tex*> &texs);

        private:
            uint64_t *m_titles = nullptr;
            uint32_t m_count = 0;
            uint64_t m_gamecardid = 0;
            std::vector<std::vector<uint8_t>> m_smdhvector;
            std::vector<std::string> m_descvector;
    };
}