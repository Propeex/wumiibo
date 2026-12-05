#pragma once
#include <cstdint>
#include <cstddef>
#include <algorithm>
// Observe completed work only; rendering cannot inflate a stale estimate.
// EWMA absorbs variation in the SD write time, and countdown is bounded
// by the latest observation until another item is actually processed.
class RegistrationEta {
public:
    void Reset(uint64_t ms,size_t completed){
        lastTime=ms;lastCount=completed;sampleCount=0;estimateMs=0;observedAt=ms;remainingMs=0;
    }
    void Observe(uint64_t ms,size_t completed,size_t remaining){
        if(completed<=lastCount||ms<=lastTime)return;
        size_t count=completed-lastCount;
        uint64_t elapsed=ms-lastTime;
        double sample=static_cast<double>(elapsed)/count;
        estimateMs=sampleCount?estimateMs*0.8+sample*0.2:sample;
        sampleCount+=count;lastCount=completed;lastTime=ms;
        observedAt=ms;remainingMs=static_cast<uint64_t>(estimateMs*remaining);
    }
    bool Ready() const{return sampleCount>=3;}
    uint64_t Seconds(uint64_t now) const{
        uint64_t delta=now>observedAt?now-observedAt:0;
        // A stalled write can legitimately increase the estimate at the next
        // observation. Never claim zero before the work is actually done.
        return std::max<uint64_t>(1,(remainingMs>delta?remainingMs-delta+999:0)/1000);
    }
private:
    uint64_t lastTime=0,observedAt=0,remainingMs=0;
    size_t lastCount=0,sampleCount=0;
    double estimateMs=0;
};
