#include "TitleManager.hpp"
#include "smdh.hpp"
#include <cstdio>
#include <sys/stat.h>
#include <algorithm>
void Utils::TitleManager::PopulateTitleList(){
    delete[] m_titles;
    m_titles = nullptr;
    m_count = 0;
    m_gamecardid = 0;
    u32 count = 0, readcount = 0;
    Result sdCount = AM_GetTitleCount(MEDIATYPE_SD, &count);
    Result sdList = -1;
    std::vector<u64> ids;
    if (R_SUCCEEDED(sdCount) && count) {
        ids.resize(count);
        sdList = AM_GetTitleList(&readcount, MEDIATYPE_SD, count, ids.data());
        if (R_SUCCEEDED(sdList) && readcount <= count) ids.resize(readcount);
        else ids.clear();
    }
    FS_CardType type;
    Result cardType = FSUSER_GetCardType(&type);
    Result cardList = -1;
    if (R_SUCCEEDED(cardType) && type == CARD_CTR) {
        u32 actual = 0;
        u64 card = 0;
        cardList = AM_GetTitleList(&actual, MEDIATYPE_GAME_CARD, 1, &card);
        if (R_SUCCEEDED(cardList) && actual == 1 && card) {
            m_gamecardid = card;
            if (std::find(ids.begin(), ids.end(), card) == ids.end()) ids.push_back(card);
        }
    }
    m_count = ids.size();
    m_titles = new u64[m_count + 1]();
    std::copy(ids.begin(), ids.end(), m_titles);
    mkdir("/3ds/wumiibo", 0777);
    FILE* log = fopen("/3ds/wumiibo/title-scan.txt", "w");
    if (log) {
        fprintf(log, "SD count=%08lX list=%08lX count=%lu read=%lu; card type=%08lX list=%08lX\n",
            (unsigned long)sdCount, (unsigned long)sdList, (unsigned long)count, (unsigned long)readcount,
            (unsigned long)cardType, (unsigned long)cardList);
        for (auto id : ids) if ((id >> 32) == 0x00040000)
            fprintf(log, "BASE %016llX\n", (unsigned long long)id);
        fclose(log);
    }
}

FS_Path fs_make_path_binary(const void* data, u32 size) {
    FS_Path path = {PATH_BINARY, size, data};
    return path;
}

void u16tou8(std::string &buf, const u16 *input, size_t bufsize) {
    char *data = new char[bufsize + 1];
    ssize_t units = utf16_to_utf8((u8*)data, input, bufsize);
    if (units < 0 || static_cast<size_t>(units) > bufsize)
        units = 0;
    data[units] = 0;
    buf = data;
    delete[] data;
}

static std::string FallbackTitle(u64 id) {
    switch (id) {
        case 0x0004000000086500ULL: return "튀어나와요 동물의 숲";
        case 0x0004000000199000ULL: return "튀어나와요 동물의 숲 amiibo+";
        case 0x0004000000188E00ULL: return "파이어 엠블렘 if";
        case 0x00040000001D7500ULL: return "털실 커비 이야기 플러스";
        default: {
            char text[32];
            snprintf(text, sizeof(text), "ID: %016llX", (unsigned long long)id);
            return text;
        }
    }
}

void Utils::TitleManager::PopulateIcons(uint64_t *titles, uint32_t count, const std::map<uint64_t,std::string>& koreanTitles)
{
    static const u32 filepath[5] = {0, 0, 2, 0x6E6F6369, 0};
    m_smdhvector.clear();
    m_descvector.clear();
    FILE* log = fopen("/3ds/wumiibo/title-scan.txt", "a");
    for (uint32_t i = 0; i < count; ++i) {
        SMDH smdh = {};
        std::vector<uint8_t> data(0x480, 0);
        // Keep exactly one description/icon per compatible ID, including read failures.
        // Otherwise the upstream implementation silently drops games and shifts indices.
        std::string descstr = FallbackTitle(titles[i]);
        u32 media = titles[i] == m_gamecardid ? MEDIATYPE_GAME_CARD : MEDIATYPE_SD;
        u32 archivepath[4] = {(u32)titles[i], (u32)(titles[i] >> 32), media, 0};
        Handle filehandle = 0;
        Result ret = FSUSER_OpenFileDirectly(&filehandle, ARCHIVE_SAVEDATA_AND_CONTENT,
            fs_make_path_binary(archivepath, sizeof(archivepath)),
            fs_make_path_binary(filepath, sizeof(filepath)), FS_OPEN_READ, 0);
        Result read = -1;
        u32 bytesRead = 0;
        bool valid = false;
        if (R_SUCCEEDED(ret)) {
            read = FSFILE_Read(filehandle, &bytesRead, 0, &smdh, sizeof(SMDH));
            FSFILE_Close(filehandle);
            valid = R_SUCCEEDED(read) && bytesRead == sizeof(SMDH) && memcmp(smdh.magic, "SMDH", 4) == 0;
            if (valid) {
                const u16* name = smdh.titles[7].shortdescription;
                if (!name[0]) name = smdh.titles[1].shortdescription;
                if (!name[0]) name = smdh.titles[0].shortdescription;
                u16 terminated[0x41] = {};
                memcpy(terminated, name, 0x40 * sizeof(u16));
                std::string decoded;
                u16tou8(decoded, terminated, 0x100);
                if (!decoded.empty()) descstr = decoded;
                std::copy(smdh.smallicon, smdh.smallicon + 0x480, data.begin());
            }
        }
        auto translated=koreanTitles.find(titles[i]);
        if(translated!=koreanTitles.end())descstr=translated->second;
        if (!valid) {
            // A visible checker tile for titles whose SMDH icon is unavailable.
            for (size_t j=0; j<data.size(); j+=2) { data[j]=0xEF; data[j+1]=0x7B; }
        }
        m_smdhvector.push_back(std::move(data));
        m_descvector.push_back(descstr);
        if (log) fprintf(log, "MATCH %016llX media=%lu open=%08lX read=%08lX bytes=%lu smdh=%d\n",
            (unsigned long long)titles[i], (unsigned long)media, (unsigned long)ret,
            (unsigned long)read, (unsigned long)bytesRead, valid ? 1 : 0);
    }
    if (log) fclose(log);
}

void Utils::TitleManager::ConvertIconsToC2DImage(std::vector<C2D_Image> &images, std::vector<C3D_Tex*> &texs){
    texs.resize(m_smdhvector.size());
    static const Tex3DS_SubTexture subt3x = {24, 24, 0.0f, 24 / 32.0f, 24 / 32.0f, 0.0f};
    for(int i = 0; i < m_smdhvector.size(); i++)
    {
        texs[i] = new C3D_Tex;
        C3D_TexInit(texs[i], 32, 32, GPU_RGB565);
        uint16_t* dest = (uint16_t*)texs[i]->data + (32 - 24) * 32;
        uint16_t* src  = (uint16_t*)m_smdhvector[i].data();
        for (int j = 0; j < 24; j += 8)
        {
            std::copy(src, src + 24 * 8, dest);
            src += 24 * 8;
            dest += 32 * 8;
        }
       images.push_back({texs[i], &subt3x});
    }
}