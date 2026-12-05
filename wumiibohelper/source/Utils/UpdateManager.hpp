#pragma once
#include <cstdint>
#include <string>
#include <functional>
#include "DatabaseSchema.hpp"
namespace Utils::Updates {
constexpr const char* kRoot = "/3ds/wumiibo/update";
constexpr uint32_t kAppVersion = 145; // CIA TMD 0.9.1
constexpr uint64_t kTitle = 0x0004000000DF1100ULL;
using Cancel = std::function<bool()>;
using Status = std::function<void(const std::string&)>;
using Progress = std::function<void(uint64_t)>;
bool ReadFile(const std::string& path, std::string& data, size_t max);
bool WriteFile(const std::string& path, const std::string& data);
bool MakeDirs();
bool FileDigest(const std::string& path, std::string& hash, uint64_t& size, const Progress& progress = {}, const Cancel& cancel = {});
std::string Digest(const std::string& data);
bool ValidHash(const std::string& hash);
bool VerifyFile(const std::string& path, uint64_t size, const std::string& hash, const Progress& progress = {}, const Cancel& cancel = {});
bool CopyVerified(const std::string& from, const std::string& to, const std::string& hash, uint64_t size, const Progress& copy = {}, const Progress& verify = {}, const Cancel& cancel = {});
bool Fetch(const std::string& url, const std::string& path, uint64_t max, const Cancel& cancel, const Progress& progress = {}, std::string* error = nullptr, bool resume = false);
bool LoadDb(DynamicJsonDocument& doc, uint32_t& version, int& slot);
std::string UpdateDatabase(const Cancel& cancel, const Status& status);
std::string StageProgram(const Cancel& cancel, const Status& status);
std::string ApplyProgram(const Status& status);
bool HasPendingProgram();
bool HasRollback();
bool NeedsRecoveryScreen();
bool ConfirmProgramBoot();
}
