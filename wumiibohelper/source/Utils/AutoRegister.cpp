#include "AutoRegister.hpp"
#include "../../../source/SeriesCatalog.h"
#include <map>
#include <array>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <set>
#include <sys/stat.h>
#include <unistd.h>

namespace {
using ID = uint64_t;
using Catalog = std::map<std::string, ID>;
constexpr size_t kBinSize = 540, kIdOffset = 0x1dc, kNameMax = 80;
bool Cancelled(const Utils::CancelRegistration& stop) { return stop && stop(); }
bool ParseId(const std::string& input, ID& id) {
    if (input.size() != 18 || input.compare(0, 2, "0x") != 0) return false;
    id = 0;
    for (size_t i = 2; i < input.size(); ++i) {
        char c = input[i];
        unsigned n = c >= '0' && c <= '9' ? c - '0' :
            c >= 'a' && c <= 'f' ? c - 'a' + 10 :
            c >= 'A' && c <= 'F' ? c - 'A' + 10 : 16;
        if (n >= 16) return false;
        id = (id << 4) | n;
    }
    return id != 0;
}
std::string Hex(ID id) {
    char s[17];
    snprintf(s, sizeof(s), "%016llX", static_cast<unsigned long long>(id));
    return s;
}
// UTF-8 prefix that never cuts a multibyte sequence.
std::string TrimName(std::string s, size_t limit) {
    for (char& c : s) {
        unsigned char u = static_cast<unsigned char>(c);
        if (u < 32 || (u < 128 && strchr("\\/:*?\"<>|", c))) c = '_';
    }
    if (s.size() > limit) {
        size_t n = limit;
        while (n && (static_cast<unsigned char>(s[n]) & 0xc0) == 0x80) --n;
        s.resize(n);
    }
    while (!s.empty() && (s.back() == '.' || s.back() == ' ')) s.pop_back();
    return s.empty() ? "amiibo" : s;
}
bool Directory(const std::string& p) {
    if (mkdir(p.c_str(), 0777) == 0) return true;
    struct stat st{};
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}
enum class ReadResult { Valid, Other, Error };
ReadResult ReadId(const std::string& path, ID& id) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return ReadResult::Error;
    std::array<unsigned char, kBinSize + 1> data{};
    size_t n = fread(data.data(), 1, data.size(), f);
    bool error = ferror(f);
    if (fclose(f) != 0) error = true;
    if (error) return ReadResult::Error;
    if (n != kBinSize || data[2] != 0x0f || data[3] != 0xe0 ||
        (data[0xc] == 0xf1 && data[0xd] == 0x10)) return ReadResult::Other;
    id = 0;
    for (size_t i = 0; i < 8; ++i) id = (id << 8) | data[kIdOffset + i];
    return id ? ReadResult::Valid : ReadResult::Other;
}
bool HasBinSuffix(const std::string& s) {
    if (s.size() < 4) return false;
    auto x = s.substr(s.size() - 4);
    for (char& c : x) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return x == ".bin";
}
// A scan failure must not be interpreted as "no existing files".
bool Scan(const std::string& dir, std::set<ID>& ids, unsigned depth,
          const Utils::CancelRegistration& stop, Utils::RegistryResult& result,
          const Utils::RegistryProgress& progress, Catalog* catalog = nullptr) {
    if (depth > 8 || Cancelled(stop)) return false;
    DIR* d = opendir(dir.c_str());
    if (!d) return false;
    bool ok = true;
    for (;;) {
        if (Cancelled(stop)) { ok = false; break; }
        errno = 0;
        dirent* e = readdir(d);
        if (!e) { if (errno) ok = false; break; }
        std::string name = e->d_name;
        if (name == "." || name == "..") continue;
        std::string path = dir + "/" + name;
        struct stat st{};
        if (stat(path.c_str(), &st) != 0) { ok = false; break; }
        if (S_ISDIR(st.st_mode)) {
            if (!Scan(path, ids, depth + 1, stop, result, progress)) { ok = false; break; }
        } else if (S_ISREG(st.st_mode) && HasBinSuffix(name)) {
            ID id = 0;
            const auto read = ReadId(path, id);
            if (read == ReadResult::Error) { ok = false; break; }
            if (read == ReadResult::Valid) {
                ids.insert(id);
                if(catalog && depth==0 && name.size() < SeriesCatalog::NameBytes &&
                   name[0]!='.' && name.compare(name.size()-4,4,".bin")==0 &&
                   catalog->size()<SeriesCatalog::MaxRecords) catalog->emplace(name,id);
            }
            else ++result.malformed;
            ++result.scanned;
            if (progress) progress(Utils::RegistryPhase::Scan, result);
        }
    }
    if (closedir(d) != 0) ok = false;
    return ok;
}
bool Absent(const std::string& path) {
    struct stat st{};
    return stat(path.c_str(), &st) != 0 && errno == ENOENT;
}
bool WriteNew(const std::string& dir, const std::string& name, ID id, std::string& savedName) {
    // Keep names under the existing game's 80-byte list entry limit.
    std::string dest;
    for (unsigned i = 0; i < 1000; ++i) {
        std::string suffix = i == 0 ? "" : " [" + Hex(id) + (i == 1 ? "" : "-" + std::to_string(i)) + "]";
        dest = dir + "/" + TrimName(name, kNameMax - 4 - suffix.size()) + suffix + ".bin";
        if (Absent(dest)) break;
        dest.clear();
    }
    if (dest.empty()) return false;
    std::array<unsigned char, kBinSize> bytes{};
    bytes[2] = 0x0f; bytes[3] = 0xe0;
    for (size_t i = 0; i < 8; ++i) bytes[kIdOffset + i] = static_cast<unsigned char>(id >> (56 - i * 8));
    // O_EXCL means an interrupted older attempt is never overwritten.
    std::string tmp;
    int fd = -1;
    for (unsigned i = 0; i < 1000; ++i) {
        tmp = dir + "/.kr-" + Hex(id) + "-" + std::to_string(i) + ".tmp";
        fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
        if (fd >= 0) break;
        if (errno != EEXIST) return false;
    }
    if (fd < 0) return false;
    FILE* f = fdopen(fd, "wb");
    if (!f) { close(fd); remove(tmp.c_str()); return false; }
    bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    ID saved = 0;
    ok = ok && ReadId(tmp, saved) == ReadResult::Valid && saved == id;
    // There is one writer in the Helper. Recheck destination before commit.
    if (ok && Absent(dest) && rename(tmp.c_str(), dest.c_str()) == 0) { savedName=dest.substr(dir.size()+1); return true; }
    remove(tmp.c_str());
    return false;
}
// Cache is one small, versioned file per game. Its exact ID set (not names or
// a DB version string) is authoritative on ordinary launches. External edits
// are deliberately detected only by explicit inspection.
constexpr size_t kMaxCached = 16384;
constexpr char kCacheMagic[] = "WKRREG01";
using Bytes = std::vector<unsigned char>;
void Put64(Bytes& b, ID value) {
    for (int i = 7; i >= 0; --i) b.push_back(static_cast<unsigned char>(value >> (8*i)));
}
ID Get64(const Bytes& b, size_t pos) {
    ID value = 0;
    for (size_t i = 0; i < 8; ++i) value = (value << 8) | b[pos+i];
    return value;
}
ID Hash(const Bytes& b, size_t n) {
    ID h = 14695981039346656037ULL;
    for (size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 1099511628211ULL; }
    return h;
}
std::string CachePath(const std::string& dir) { return dir + "/.kr-registry-v1"; }
bool ReadCache(const std::string& path, ID title, std::set<ID>& ids) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    Bytes b;
    bool ok = fseek(f, 0, SEEK_END) == 0;
    long size = ok ? ftell(f) : -1;
    ok = ok && size >= 32 && size <= static_cast<long>(32 + kMaxCached*8)
         && size % 8 == 0 && fseek(f, 0, SEEK_SET) == 0;
    if (ok) { b.resize(size); ok = fread(b.data(), 1, b.size(), f) == b.size(); }
    if (fclose(f) != 0) ok = false;
    if (!ok || memcmp(b.data(), kCacheMagic, 8) != 0 || Get64(b, 8) != title ||
        Get64(b, 16) != (b.size()-32)/8 || Get64(b, b.size()-8) != Hash(b, b.size()-8)) return false;
    std::set<ID> parsed;
    ID prev = 0;
    for (size_t i = 24; i < b.size()-8; i += 8) {
        ID id = Get64(b, i);
        if (!id || id <= prev) return false;
        parsed.insert(id); prev = id;
    }
    ids.swap(parsed);
    return true;
}
bool InvalidateCache(const std::string& path) {
    return remove(path.c_str()) == 0 || errno == ENOENT;
}
bool SaveCache(const std::string& path, ID title, const std::set<ID>& ids) {
    if (ids.size() > kMaxCached) return false;
    Bytes b(kCacheMagic, kCacheMagic+8);
    Put64(b, title); Put64(b, ids.size());
    for (ID id : ids) Put64(b, id);
    Put64(b, Hash(b, b.size()));
    const std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(b.data(), 1, b.size(), f) == b.size();
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    std::set<ID> verified;
    ok = ok && ReadCache(tmp, title, verified) && verified == ids;
    // FAT need not support rename-over-existing. The old cache is removed
    // before any BIN changes; if interrupted, next startup safely rescans.
    if (ok && InvalidateCache(path) && rename(tmp.c_str(), path.c_str()) == 0) return true;
    remove(tmp.c_str()); return false;
}
std::string CatalogPath(const std::string& dir) { return dir + "/" + SeriesCatalog::FileName; }
bool ReadCatalog(const std::string& path, ID title, Catalog& catalog) {
    using namespace SeriesCatalog;
    FILE* f=fopen(path.c_str(),"rb");if(!f)return false;
    bool ok=fseek(f,0,SEEK_END)==0;
    long n=ok?ftell(f):-1;
    ok=ok&&n>=0&&ValidSize(static_cast<uint64_t>(n))&&fseek(f,0,SEEK_SET)==0;
    Bytes b;
    if(ok){b.resize(n);ok=fread(b.data(),1,b.size(),f)==b.size();}
    if(fclose(f)!=0)ok=false;
    if(!ok||memcmp(b.data(),Magic,8)||Read64(b.data()+8)!=title||
       Read64(b.data()+b.size()-8)!=SeriesCatalog::Hash(Offset,b.data(),b.size()-8))return false;
    Catalog parsed;
    for(size_t i=HeaderBytes;i<b.size()-TrailerBytes;i+=RecordBytes){
        const auto* p=b.data()+i;
        if(!ValidRecord(p)||!parsed.emplace(reinterpret_cast<const char*>(p),Read64(p+NameBytes)).second)return false;
    }
    catalog.swap(parsed);return true;
}
bool SaveCatalog(const std::string& path,ID title,const Catalog& catalog) {
    using namespace SeriesCatalog;
    if(catalog.size()>MaxRecords)return false;
    Bytes b(HeaderBytes+catalog.size()*RecordBytes+TrailerBytes,0);
    memcpy(b.data(),Magic,8);Write64(b.data()+8,title);
    size_t pos=HeaderBytes;
    for(const auto& item:catalog){
        if(item.first.size()>=NameBytes)return false;
        memcpy(b.data()+pos,item.first.data(),item.first.size());
        Write64(b.data()+pos+NameBytes,item.second);
        if(!ValidRecord(b.data()+pos))return false;
        pos+=RecordBytes;
    }
    Write64(b.data()+pos,SeriesCatalog::Hash(Offset,b.data(),pos));
    const std::string tmp=path+".tmp";
    FILE* f=fopen(tmp.c_str(),"wb");if(!f)return false;
    bool ok=fwrite(b.data(),1,b.size(),f)==b.size();
    if(fflush(f)!=0)ok=false;
    if(fclose(f)!=0)ok=false;
    Catalog verified;
    ok=ok&&ReadCatalog(tmp,title,verified)&&verified==catalog;
    if(ok&&InvalidateCache(path)&&rename(tmp.c_str(),path.c_str())==0)return true;
    remove(tmp.c_str());return false;
}
using ValidItems = std::vector<std::pair<std::string, ID>>;
ValidItems Validate(const Utils::RegistryItems& items, Utils::RegistryResult& result) {
    std::set<ID> wanted;
    ValidItems valid;
    for (const auto& item : items) {
        ID id = 0;
        if (!ParseId(item.second, id)) { ++result.failed; ++result.required; continue; }
        if (wanted.insert(id).second) valid.emplace_back(item.first, id);
    }
    result.required += valid.size();
    return valid;
}
void Report(const Utils::RegistryProgress& cb, Utils::RegistryPhase phase, const Utils::RegistryResult& r) {
    if (cb) cb(phase, r);
}
}

size_t Utils::CountRegistryItems(const RegistryItems& items) {
    RegistryResult result;
    Validate(items, result);
    return result.required;
}
Utils::RegistryResult Utils::RegisterGameAmiibos(const std::string& root, uint64_t title,
                                                const RegistryItems& items,
                                                const CancelRegistration& stop,
                                                const RegistryProgress& progress, bool forceScan) {
    RegistryResult result;
    std::set<ID> known;
    auto valid = Validate(items, result);
    auto finish = [&] { Report(progress, RegistryPhase::Finished, result); return result; };
    if (Cancelled(stop)) { result.cancelled = true; return finish(); }
    if (valid.empty()) return finish();
    const std::string dir = root + "/" + Hex(title);
    const auto cache = CachePath(dir);
    const auto catalogPath=CatalogPath(dir);
    Catalog catalog;
    const bool cached = !forceScan && ReadCache(cache, title, known) && ReadCatalog(catalogPath,title,catalog);
    if(!cached){known.clear();catalog.clear();}
    if (cached) {
        for (const auto& item : valid) if (known.count(item.second)) ++result.existing;
        if (result.Complete()) {
            result.cacheHit = result.cacheSaved = true;
            return finish(); // no stat, opendir, or BIN reads
        }
    } else {
        Report(progress, RegistryPhase::Scan, result);
        if (!Directory(root) || !Directory(dir) || !Scan(dir, known, 0, stop, result, progress, &catalog)) {
            result.cancelled = Cancelled(stop);
            if (!result.cancelled) result.failed += valid.size();
            return finish();
        }
        for (const auto& item : valid) if (known.count(item.second)) ++result.existing;
    }
    if (Cancelled(stop)) { result.cancelled = true; return finish(); }
    // Invalidate before the first write. A partial new registration must
    // never leave an older complete cache that omits already-created IDs.
    if (!InvalidateCache(cache) || !InvalidateCache(catalogPath)) {
        result.failed += valid.size() - result.existing;
        if (!result.failed) ++result.failed;
        return finish();
    }
    Report(progress, RegistryPhase::Register, result);
    for (const auto& item : valid) {
        if (Cancelled(stop)) { result.cancelled = true; break; }
        if (known.count(item.second)) continue;
        std::string savedName;
        if (WriteNew(dir, item.first, item.second, savedName)) {
            known.insert(item.second); ++result.created;
            if(catalog.size()<SeriesCatalog::MaxRecords)catalog.emplace(savedName,item.second);
        } else ++result.failed;
        Report(progress, RegistryPhase::Register, result);
    }
    if (result.Complete()) result.cacheSaved = SaveCatalog(catalogPath,title,catalog) && SaveCache(cache, title, known);
    return finish();
}

Utils::RegistryResult Utils::InspectGameAmiibos(const std::string& root, uint64_t title,
                                               const RegistryItems& items,
                                               const CancelRegistration& stop,
                                               const RegistryProgress& progress) {
    RegistryResult result;
    std::set<ID> known;
    Catalog catalog;
    auto valid = Validate(items, result);
    const auto dir = root + "/" + Hex(title);
    Report(progress, RegistryPhase::Scan, result);
    struct stat st{};
    const int found = stat(dir.c_str(), &st);
    if (found == 0) {
        if (!S_ISDIR(st.st_mode) || !Scan(dir, known, 0, stop, result, progress, &catalog)) {
            result.cancelled = Cancelled(stop);
            if (!result.cancelled) ++result.failed;
        }
    } else if (errno != ENOENT) ++result.failed;
    if (Cancelled(stop)) result.cancelled = true;
    if (!result.cancelled && !result.failed) {
        for (const auto& item : valid) {
            if (known.count(item.second)) ++result.existing;
            else ++result.missing;
        }
    }
    // Refresh only derived metadata, never modify a BIN or UID. A missing ID
    // invalidates the old fast-registration cache until explicit repair.
    if(found==0&&!result.cancelled&&!result.failed){
        if(result.missing&&!InvalidateCache(CachePath(dir)))++result.failed;
        if(!result.failed&&!SaveCatalog(CatalogPath(dir),title,catalog))++result.failed;
    }
    Report(progress, RegistryPhase::Finished, result);
    return result;
}
