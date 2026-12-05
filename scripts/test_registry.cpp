#include "../wumiibohelper/source/Utils/AutoRegister.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unistd.h>

int main() {
    namespace fs = std::filesystem;
    const auto temp = fs::temp_directory_path() / ("wumiibo-registry-" + std::to_string(getpid()));
    fs::remove_all(temp);
    fs::create_directories(temp);
    const auto root = temp / "wumiibo";
    const uint64_t title = 0x0004000000086500ULL;
    auto game = root / "0004000000086500";
    Utils::RegistryItems items{{"쭈니", "0x0001000100010502"}, {"쭈니", "0x0002000100020502"},
                               {"부케", "0x0003000100030502"}, {"중복", "0x0001000100010502"}};
    auto first = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(first.Complete() && first.required == 3 && first.created == 3);
    auto original = game / "쭈니.bin";
    assert(fs::file_size(original) == 540);
    { std::fstream f(original, std::ios::binary|std::ios::in|std::ios::out); f.seekp(532); f.put(1); f.put(42); }
    fs::create_directory(game / "cards");
    auto moved = game / "cards" / "수정된 이름.bin";
    fs::rename(original, moved);
    std::ifstream in(moved, std::ios::binary);
    const std::string before((std::istreambuf_iterator<char>(in)), {});
    auto second = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(second.Complete() && second.existing == 3 && second.created == 0 && second.cacheHit && second.scanned == 0 && !fs::exists(original));
    std::ifstream in2(moved, std::ios::binary);
    assert(std::string((std::istreambuf_iterator<char>(in2)), {}) == before);
    // A name collision with a non-amiibo file must not overwrite that file.
    std::ofstream(game / "새 이름.bin") << "preserve me";
    items.emplace_back("새 이름", "0x0004000100040502");
    auto third = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(third.Complete() && third.existing == 3 && third.created == 1 && third.scanned == 0 && third.cacheSaved);
    assert(fs::file_size(game / "새 이름.bin") == 11);
    auto cancelled = Utils::RegisterGameAmiibos(root.string(), title, items, [] {return true;});
    assert(cancelled.cancelled && cancelled.created == 0);
    auto invalid = Utils::RegisterGameAmiibos(root.string(), title, {{"bad", "0xinvalid"}});
    assert(!invalid.Complete() && invalid.failed == 1);
    auto again = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(again.Complete() && again.existing == 4 && again.created == 0);
    // External deletion is intentionally ignored during normal launch.
    fs::remove(moved);
    auto fast = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(fast.Complete() && fast.cacheHit && fast.scanned == 0 && fast.created == 0);
    auto inspect = Utils::InspectGameAmiibos(root.string(), title, items);
    assert(!inspect.failed && inspect.missing == 1 && inspect.existing == 3 && inspect.malformed == 1);
    assert(!fs::exists(moved)); // inspect must not modify files
    auto repaired = Utils::RegisterGameAmiibos(root.string(), title, items, {}, {}, true);
    assert(repaired.Complete() && repaired.created == 1 && repaired.scanned > 0);
    assert(fs::file_size(game / "쭈니.bin") == 540);
    auto renamed = items; renamed[0].first = "다른 이름";
    auto fastRename = Utils::RegisterGameAmiibos(root.string(), title, renamed);
    assert(fastRename.cacheHit && fastRename.scanned == 0);
    // A damaged cache must trigger a safe scan, never new duplicate files.
    std::ofstream(game / ".kr-registry-v1", std::ios::trunc) << "broken";
    auto recovered = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(recovered.Complete() && recovered.created == 0 && recovered.scanned > 0 && recovered.cacheSaved);
    // Interrupt a delta after the first write; next launch must scan, not duplicate.
    items.emplace_back("새 아미보1", "0x0005000100050502");
    items.emplace_back("새 아미보2", "0x0006000100060502");
    bool stop = false;
    auto interrupted = Utils::RegisterGameAmiibos(root.string(), title, items, [&]{return stop;},
        [&](Utils::RegistryPhase phase, const Utils::RegistryResult& r){
            if (phase == Utils::RegistryPhase::Register && r.created == 1) stop = true;
        });
    assert(interrupted.cancelled && interrupted.created == 1);
    auto resumed = Utils::RegisterGameAmiibos(root.string(), title, items);
    assert(resumed.Complete() && resumed.created == 1 && resumed.existing == 5 && resumed.scanned > 0);
    fs::remove_all(temp);
    std::cout << "Registry idempotency, UID preservation, renamed/nested files, collision, cancel and incremental tests passed\n";
}
