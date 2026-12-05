#pragma once
#include "ArduinoJson.h"
#include <string>
#include <cstdint>
namespace Utils::Updates {
constexpr size_t kDbMax = 2*1024*1024;
bool ValidateDb(const std::string& data, DynamicJsonDocument& doc, uint32_t& version);
}
