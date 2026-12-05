#include <3ds.h>
#include "Utf8Path.h"
constexpr size_t WUMIIBO_MAX_ENTRIES = 512;

typedef struct 
{
    uint8_t name[0x51];
    uint8_t attributes;
} DirectoryLister_Filename;

class DirectoryLister
{
    public:
        void SetGameRoot(const char* directory);
        Result PopulateEntries(const char *directory);
        Result ListEntries();
        bool HasSelected() {
            return m_selected != -1;
        }
        bool ConstructFileLocation();
        char *GetSelectedFileLocation(){
            return m_filename;
        }
        void Reset() {
            m_selected = -1;
            m_readentries = -1;
        }
    private:
        struct FavoriteData {
            u32 magic, generation, count, checksum;
            u64 ids[WUMIIBO_MAX_ENTRIES];
            u32 hints[WUMIIBO_MAX_ENTRIES];
        };
        static u32 FavoriteChecksum(const FavoriteData& data);
        bool ReadFavorites(unsigned slot, FavoriteData& data);
        bool SaveFavorites();
        bool IsFavorite(u64 id) const;
        u32 EntryHint(size_t entry) const;
        bool IsFavoriteHint(u32 hint) const;
        bool ToggleFavorite(u64 id,u32 hint);
        u64 EntryId(size_t entry);
        void BuildView();
        void Search();
        void Classify();
        int ChooseSeries();
        void IndexEntries();
        int Jump(int group) const;
        char m_indexRoot[WUMIIBO_PATH_BYTES]{};
        u32 m_indexHints[WUMIIBO_MAX_ENTRIES]{};
        u64 m_indexIds[WUMIIBO_MAX_ENTRIES]{};
        size_t m_indexCount=0;
        FavoriteData m_favorites{}, m_scratch{};
        int m_favSlot = -1;
        char m_root[WUMIIBO_PATH_BYTES]{};
        char m_query[40]{};
        u16 m_view[WUMIIBO_MAX_ENTRIES]{};
        u64 m_ids[WUMIIBO_MAX_ENTRIES]{};
        size_t m_viewCount = 0;
        bool m_onlyFavorites = false;
        int m_series = -1;
        Handle m_fshandle;
        FS_Archive m_archive;
        size_t m_readentries = -1;
        int m_selected = -1;
        DirectoryLister_Filename m_entries[WUMIIBO_MAX_ENTRIES];
        char m_filename[WUMIIBO_PATH_BYTES];
};