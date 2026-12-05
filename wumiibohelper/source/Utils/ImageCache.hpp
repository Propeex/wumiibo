#pragma once
#include "UpdateManager.hpp"
namespace Utils::Images {
constexpr const char* Root="/3ds/wumiibo/images";
bool Sync(const Updates::Cancel& cancel,const Updates::Status& status,bool online);
}
