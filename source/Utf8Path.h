#pragma once
#include <3ds.h>
#include <cstring>
// Keep the byte buffer bounded; convert to the FS service's native UTF-16 path.
constexpr size_t WUMIIBO_PATH_BYTES = 256;
inline bool MakeUtf8Path(const char* name, u16 (&storage)[WUMIIBO_PATH_BYTES], FS_Path& path) {
    if (!name || strlen(name) >= WUMIIBO_PATH_BYTES) return false;
    ssize_t n = utf8_to_utf16(storage, reinterpret_cast<const u8*>(name), WUMIIBO_PATH_BYTES - 1);
    if (n < 0 || static_cast<size_t>(n) >= WUMIIBO_PATH_BYTES) return false;
    storage[n] = 0;
    path = fsMakePath(PATH_UTF16, storage);
    return true;
}
