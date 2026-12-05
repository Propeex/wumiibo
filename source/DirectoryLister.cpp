#include "DirectoryLister.h"
#include <cstring>
#include <algorithm>
#define NO_OF_AMIIBOS_PER_PAGE 11
extern "C" {
    #include "input.h"
    #include "draw.h"
}

Result DirectoryLister::PopulateEntries(char *directory)
{
    m_readentries = 0;
    u16 pathStorage[WUMIIBO_PATH_BYTES];
    FS_Path path;
    if(!MakeUtf8Path(directory, pathStorage, path)) return -1;
    Result ret = FSUSER_OpenArchive(&m_archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, NULL));
    if(R_FAILED(ret)) return ret;
    ret = FSUSER_OpenDirectory(&m_fshandle, m_archive, path);
    if(R_FAILED(ret)) { FSUSER_CloseArchive(m_archive); return ret; }
    memmove(m_filename, directory, strlen(directory) + 1);
    memset(&m_entries[0], 0, sizeof(m_entries[0]));
    memcpy(m_entries[0].name, "...", 4);
    m_entries[0].attributes = FS_ATTRIBUTE_DIRECTORY;
    m_readentries = 1;
    FS_DirectoryEntry entry;
    u32 count;
    while(m_readentries < WUMIIBO_MAX_ENTRIES) {
        ret = FSDIR_Read(m_fshandle, &count, 1, &entry);
        if(R_FAILED(ret) || count == 0) break;
        u8 utf8name[sizeof(m_entries[0].name)] = {};
        ssize_t len = utf16_to_utf8(utf8name, entry.name, sizeof(utf8name) - 1);
        if(len <= 0 || static_cast<size_t>(len) >= sizeof(utf8name)) continue;
        utf8name[len] = 0;
        // Filter non-amiibo files; prevent silently opening truncated paths.
        const bool dir = entry.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(!dir && (len < 4 || strcmp((const char*)utf8name + len - 4, ".bin") != 0)) continue;
        if(strlen(m_filename) + 1 + len >= sizeof(m_filename)) continue;
        auto &item = m_entries[m_readentries++];
        memset(&item, 0, sizeof(item));
        memcpy(item.name, utf8name, len + 1);
        item.attributes = entry.attributes;
    }
    FSDIR_Close(m_fshandle);
    FSUSER_CloseArchive(m_archive);
    if(R_FAILED(ret)) return ret;
    std::sort(m_entries + 1, m_entries + m_readentries, [](const DirectoryLister_Filename& a, const DirectoryLister_Filename& b) {
        bool ad = a.attributes & FS_ATTRIBUTE_DIRECTORY, bd = b.attributes & FS_ATTRIBUTE_DIRECTORY;
        if(ad != bd) return ad;
        bool ak = a.name[0] >= 0x80, bk = b.name[0] >= 0x80;
        if(ak != bk) return ak;
        return strcmp((const char*)a.name, (const char*)b.name) < 0;
    });
    return 0;
}

Result DirectoryLister::ListEntries()
{
    m_selected = 0;
    if(m_readentries == 0 || m_readentries > WUMIIBO_MAX_ENTRIES) { m_selected = -1; return -1; }
    while(true) {
        int page = m_selected / NO_OF_AMIIBOS_PER_PAGE;
        Draw_ClearFramebuffer();
        Draw_DrawString(5, 3, COLOR_TITLE, "아미보 선택");
        Draw_DrawString(5, 222, COLOR_TITLE, "A: 선택  B: 취소");
        for(int i = 0; i < NO_OF_AMIIBOS_PER_PAGE && page * NO_OF_AMIIBOS_PER_PAGE + i < (int)m_readentries; i++) {
            auto &item = m_entries[page * NO_OF_AMIIBOS_PER_PAGE + i];
            if(page * NO_OF_AMIIBOS_PER_PAGE + i == m_selected)
                Draw_DrawCharacter(5, 23 + 18 * i, COLOR_TITLE, '>');
            u16 color = (item.attributes & FS_ATTRIBUTE_DIRECTORY) ? 0x9492 : COLOR_WHITE;
            Draw_DrawStringClipped(15, 20 + 18 * i, color, (const char*)item.name);
        }
        Draw_FlushFramebuffer();
        u32 key = waitInput();
        if(key & BUTTON_B) { m_selected = -1; return -1; }
        if(key & BUTTON_A) {
            if(!(m_entries[m_selected].attributes & FS_ATTRIBUTE_DIRECTORY)) return m_selected;
            char previous[WUMIIBO_PATH_BYTES];
            strcpy(previous, m_filename);
            if(m_selected == 0) {
                if(strcmp(m_filename, "/wumiibo") != 0) {
                    char *slash = strrchr(m_filename, '/');
                    if(slash && slash != m_filename) *slash = 0;
                }
            } else if(!ConstructFileLocation()) continue;
            if(R_FAILED(PopulateEntries(m_filename))) {
                if(R_FAILED(PopulateEntries(previous))) { m_selected = -1; return -1; }
            }
            m_selected = 0;
            continue;
        }
        if(key & BUTTON_DOWN) m_selected++;
        if(key & BUTTON_UP) m_selected--;
        if(key & BUTTON_LEFT) m_selected -= NO_OF_AMIIBOS_PER_PAGE;
        if(key & BUTTON_RIGHT) m_selected += NO_OF_AMIIBOS_PER_PAGE;
        if(m_selected < 0) m_selected = (int)m_readentries - 1;
        if(m_selected >= (int)m_readentries) m_selected = 0;
    }
}

bool DirectoryLister::ConstructFileLocation()
{
    if(m_selected < 0 || m_selected >= (int)m_readentries) return false;
    const char *name = (const char*)m_entries[m_selected].name;
    if(strlen(m_filename) + 1 + strlen(name) >= sizeof(m_filename)) return false;
    strcat(m_filename, "/");
    strcat(m_filename, name);
    return true;
}
