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
    bool cancelled = false;
    bool Complete() const { return !cancelled && failed == 0 && existing + created == required; }
};
using CancelRegistration = std::function<bool()>;
RegistryResult RegisterGameAmiibos(const std::string& root, uint64_t title,
                                  const RegistryItems& items,
                                  const CancelRegistration& cancel = {});
}
