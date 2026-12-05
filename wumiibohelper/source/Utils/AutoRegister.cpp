#include "AutoRegister.hpp"
#include <array>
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
          const Utils::CancelRegistration& stop) {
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
            if (!Scan(path, ids, depth + 1, stop)) { ok = false; break; }
        } else if (S_ISREG(st.st_mode) && HasBinSuffix(name)) {
            ID id = 0;
            const auto read = ReadId(path, id);
            if (read == ReadResult::Error) { ok = false; break; }
            if (read == ReadResult::Valid) ids.insert(id);
        }
    }
    if (closedir(d) != 0) ok = false;
    return ok;
}
bool Absent(const std::string& path) {
    struct stat st{};
    return stat(path.c_str(), &st) != 0 && errno == ENOENT;
}
bool WriteNew(const std::string& dir, const std::string& name, ID id) {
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
    if (ok && Absent(dest) && rename(tmp.c_str(), dest.c_str()) == 0) return true;
    remove(tmp.c_str());
    return false;
}
}

Utils::RegistryResult Utils::RegisterGameAmiibos(const std::string& root, uint64_t title,
                                                const RegistryItems& items,
                                                const CancelRegistration& stop) {
    RegistryResult result;
    std::set<ID> wanted, known;
    std::vector<std::pair<std::string, ID>> valid;
    for (const auto& item : items) {
        ID id = 0;
        if (!ParseId(item.second, id)) { ++result.failed; ++result.required; continue; }
        if (wanted.insert(id).second) valid.emplace_back(item.first, id);
    }
    result.required += valid.size();
    if (Cancelled(stop)) { result.cancelled = true; return result; }
    if (valid.empty()) return result;
    const std::string dir = root + "/" + Hex(title);
    if (!Directory(root) || !Directory(dir) || !Scan(dir, known, 0, stop)) {
        result.cancelled = Cancelled(stop);
        if (!result.cancelled) result.failed += valid.size();
        return result;
    }
    for (const auto& item : valid) {
        if (Cancelled(stop)) { result.cancelled = true; break; }
        if (known.count(item.second)) ++result.existing;
        else if (WriteNew(dir, item.first, item.second)) {
            known.insert(item.second); ++result.created;
        } else ++result.failed;
    }
    return result;
}
