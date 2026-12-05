#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace Utils {
using RegistryItems = std::vector<std::pair<std::string, std::string>>;
struct RegistryResult {
    size_t required = 0, existing = 0, created = 0, failed = 0;
    size_t scanned = 0, malformed = 0, missing = 0;
    bool cancelled = false, cacheHit = false, cacheSaved = false;
    bool Complete() const { return !cancelled && failed == 0 && existing + created == required; }
};
enum class RegistryPhase { Scan, Register, Finished };
using CancelRegistration = std::function<bool()>;
using RegistryProgress = std::function<void(RegistryPhase, const RegistryResult&)>;
size_t CountRegistryItems(const RegistryItems& items);
RegistryResult RegisterGameAmiibos(const std::string& root, uint64_t title,
                                  const RegistryItems& items,
                                  const CancelRegistration& cancel = {},
                                  const RegistryProgress& progress = {},
                                  bool forceScan = false);
RegistryResult InspectGameAmiibos(const std::string& root, uint64_t title,
                                 const RegistryItems& items,
                                 const CancelRegistration& cancel = {},
                                 const RegistryProgress& progress = {});
}
