#include "Configuration.h"
#include <cstdlib>
extern "C"
{
    #include "ini.h"
    #include "logger.h"
}

static int keystrtokeyval(char *str)
{
    int val = 0;
    key_s keys[] = {
        { "A",      KEY_A},
        { "B",      KEY_B},
        { "SELECT", KEY_SELECT},
        { "START" , KEY_START},
        { "RIGHT",  KEY_DRIGHT},
        { "LEFT",   KEY_DLEFT},
        { "UP",     KEY_DUP},
        { "DOWN",   KEY_DDOWN},
        { "R",      KEY_R},
        { "L",      KEY_L},
        { "X",      KEY_X},
        { "Y",      KEY_Y}

    };
    char *key;
    key = strtok(str, "+");

    while(key != NULL)
    {
        while(key[0] == ' ') key++;
        for (int i = 0; i < 12; i++)
        {
            if(strncmp(keys[i].key, key, strlen(keys[i].key)) == 0)
                val |= keys[i].val;
        }
        key = strtok(NULL, "+");
    }
    return val;
}

Result Configuration::ReadINI(const char *loc)
{
    Handle file = 0;
    Result ret = FSUSER_OpenFileDirectly(&file, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, NULL),
                                       fsMakePath(PATH_ASCII, loc), FS_OPEN_READ, 0);
    if (R_FAILED(ret)) return ret;
    u64 size = 0;
    u32 bytes = 0;
    ret = FSFILE_GetSize(file, &size);
    if (R_SUCCEEDED(ret) && size < sizeof(m_data)) {
        memset(m_data, 0, sizeof(m_data));
        ret = FSFILE_Read(file, &bytes, 0, m_data, (u32)size);
        if (R_SUCCEEDED(ret) && bytes != size) ret = -1;
        if (R_SUCCEEDED(ret)) m_data[bytes] = '\0';
    } else if (R_SUCCEEDED(ret)) {
        ret = -1;
    }
    FSFILE_Close(file);
    return ret;
}

int Configuration::ParseINI()
{
    ini_t config;
    int res = ini_load_string(&config, m_data);
    if(res < 0)
        return -1;
    char *menubuttons = (char*)ini_get(&config, "config", "menubuttons");
    char *debug = (char*)ini_get(&config, "config", "debug");
    if (debug) m_debug = atoi(debug);
    setLogEnable(m_debug > 0);
    if (menubuttons) {
        const u32 combo = keystrtokeyval(menubuttons);
        if (combo) m_keyval = combo;
    }
    // ini_load_string borrows the fixed member buffer; do not free it.
    return 0;
}