#pragma once
#include <3ds.h>
#include <algorithm>
#include <string>
#include "../ui.hpp"
#include "../Utils/AutoRegister.hpp"

// Worker only publishes plain snapshots. All citro2d work is on the main thread.
class RegistryProgressView {
public:
    RegistryProgressView() { LightLock_Init(&lock); }
    void Begin() {
        LightLock_Lock(&lock);
        message.clear(); title.clear(); active = false; lastPublish = 0;
        totals = {}; offset = total = gameIndex = gameCount = 0;
        started = sampleTime = osGetTime(); sampleDone = 0;
        LightLock_Unlock(&lock);
        rendered.clear();
        lastDraw = 0;
    }
    void Message(const std::string& msg) {
        LightLock_Lock(&lock);
        message = msg; active = false;
        LightLock_Unlock(&lock);
    }
    void SetGame(const std::string& name, size_t index, size_t count, size_t completed, size_t all) {
        LightLock_Lock(&lock);
        title = name; gameIndex = index; gameCount = count; offset = completed; total = all;
        active = true; phase = Utils::RegistryPhase::Scan; totals = {};
        lastPublish = 0; sampleTime = osGetTime(); sampleDone = 0;
        LightLock_Unlock(&lock);
    }
    void Publish(Utils::RegistryPhase p, const Utils::RegistryResult& r) {
        const u64 now = osGetTime();
        LightLock_Lock(&lock);
        if (p != phase || p == Utils::RegistryPhase::Finished || now - lastPublish >= 150) {
            if (p != phase) {
                sampleTime = now;
                sampleDone = r.created + r.failed;
            }
            phase = p; totals = r; lastPublish = now;
        }
        LightLock_Unlock(&lock);
    }
    void Render(C2D_TextBuf buf, C2D_Text& text) {
        const u64 now = osGetTime();
        LightLock_Lock(&lock);
        const bool show = active;
        const auto r = totals;
        const auto p = phase;
        const auto name = title;
        const auto msg = message;
        const size_t prior = offset, all = total, idx = gameIndex, count = gameCount;
        const u64 begin = started, sample = sampleTime;
        const size_t base = sampleDone;
        LightLock_Unlock(&lock);
        const size_t done = std::min(r.required, r.existing + r.created + r.failed);
        const size_t overall = std::min(all, prior + done);
        const bool scanning = p == Utils::RegistryPhase::Scan;
        std::string str;
        if (show) {
            str = name + "\n게임 " + std::to_string(idx) + "/" + std::to_string(count) + "\n";
            if (scanning) {
                str += "기존 파일 확인 중: " + std::to_string(r.scanned) + "개\n남은 시간: 계산 중";
            } else {
                str += r.cacheHit ? "이미 등록됨 · 검사 생략\n" : "아미보 등록 중\n";
                str += std::to_string(done) + "/" + std::to_string(r.required) + "개";
                if (r.required) str += " (" + std::to_string(done*100/r.required) + "%)";
                str += "\n기존 " + std::to_string(r.existing) + " / 신규 " + std::to_string(r.created) + " / 실패 " + std::to_string(r.failed);
                const size_t n = r.created + r.failed;
                const u64 elapsed = now >= sample ? now - sample : 0;
                if (done >= r.required && r.required) str += "\n현재 게임 처리 완료";
                else if (n > base + 2 && elapsed >= 1000 && r.required > done) {
                    const u64 secs = (elapsed * (r.required - done) / (n - base) + 999) / 1000;
                    str += "\n현재 게임 예상 남은 시간: " + std::to_string(secs/60) + "분 " + std::to_string(secs%60) + "초";
                } else str += "\n남은 시간: 계산 중";
            }
            if (all) str += "\n전체 " + std::to_string(overall) + "/" + std::to_string(all) + "개 (" + std::to_string(overall*100/all) + "%)";
            str += "\n경과 " + std::to_string(now >= begin ? (now-begin)/1000 : 0) + "초";
        } else str = msg;
        if (str != rendered && (rendered.empty() || now - lastDraw >= 150 || !show)) {
            C2D_TextBufClear(buf);
            rendered = str; lastDraw = now;
            ui::ParseText(&text, buf, rendered.c_str());
            C2D_TextOptimize(&text);
        }
        C2D_DrawText(&text, C2D_AlignCenter, 160.0f, show ? 26.0f : 70.0f, 1.0f, 0.43f, 0.43f);
        if (show) {
            DrawBar(168, scanning || !r.required ? 0.0f : float(done)/r.required);
            DrawBar(190, all ? float(overall)/all : 0.0f);
        }
    }
private:
    static void DrawBar(float y, float ratio) {
        C2D_DrawRectSolid(20, y, 0.5f, 280, 10, C2D_Color32(205, 210, 215, 255));
        if (ratio > 0) C2D_DrawRectSolid(20, y, 0.6f, 280*std::min(1.0f, ratio), 10, C2D_Color32(34, 126, 230, 255));
    }
    LightLock lock;
    std::string message, title, rendered;
    bool active = false;
    size_t offset = 0, total = 0, gameIndex = 0, gameCount = 0, sampleDone = 0;
    u64 started = 0, lastPublish = 0, sampleTime = 0, lastDraw = 0;
    Utils::RegistryPhase phase = Utils::RegistryPhase::Scan;
    Utils::RegistryResult totals{};
};
