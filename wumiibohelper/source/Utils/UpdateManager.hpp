#pragma once
#include <cstdint>
#include <string>
#include <functional>
#include "ArduinoJson.h"
namespace Utils::Updates {
constexpr const char* kRoot = "/3ds/wumiibo/update";
constexpr uint32_t kAppVersion = 112; // CIA TMD 0.7.0
constexpr uint64_t kTitle = 0x0004000000DF1100ULL;
constexpr uint64_t kRecoveryTitle = 0x0004000000DF1200ULL;
constexpr size_t kDbMax = 2*1024*1024;
using Cancel = std::function<bool()>;
using Status = std::function<void(const std::string&)>;
bool ReadFile(const std::string& path, std::string& data, size_t max);
bool WriteFile(const std::string& path, const std::string& data);
bool MakeDirs();
bool FileDigest(const std::string& path, std::string& hash, uint64_t& size);
std::string Digest(const std::string& data);
bool ValidHash(const std::string& hash);
bool VerifyFile(const std::string& path, uint64_t size, const std::string& hash);
bool CopyVerified(const std::string& from, const std::string& to, const std::string& hash, uint64_t size);
bool Fetch(const std::string& url, const std::string& path, uint64_t max, const Cancel& cancel);
bool ValidateDb(const std::string& data, DynamicJsonDocument& doc, uint32_t& version);
bool LoadDb(DynamicJsonDocument& doc, uint32_t& version, int& slot);
std::string UpdateDatabase(const Cancel& cancel, const Status& status);
std::string StageProgram(const Cancel& cancel, const Status& status);
std::string ApplyProgram(const Status& status);
bool HasPendingProgram();
bool HasRollback();
}
