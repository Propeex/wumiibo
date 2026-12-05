#pragma once
#include <cstdint>
#include <algorithm>
// Per-stage byte ETA. Sample only completed work, not rendering frames.
class UpdateEta {
public:
    explicit UpdateEta(uint64_t start,uint64_t offset=0):sampleTime(start),lastMovement(start),latest(offset),sampleBytes(offset){}
    uint64_t KibPerSecond() const {
        return msPerByte>0?static_cast<uint64_t>(std::min(1000000.0,1000.0/(1024.0*msPerByte))):0;
    }
    void Observe(uint64_t now,uint64_t done) {
        if(done>latest){latest=done;lastMovement=now;}
        if(now<=sampleTime||now-sampleTime<500||done<=sampleBytes)return;
        const double sample=double(now-sampleTime)/double(done-sampleBytes);
        msPerByte=samples?msPerByte*0.75+sample*0.25:sample;
        ++samples;sampleTime=now;sampleBytes=done;
    }
    bool Stalled(uint64_t now)const{return now>=lastMovement&&now-lastMovement>=5000;}
    bool Ready(uint64_t now)const{return samples>=2&&!Stalled(now);}
    uint64_t Seconds(uint64_t total,uint64_t done)const {
        if(done>=total)return 0;
        const double seconds=msPerByte*double(total-done)/1000.0;
        // Bound unreasonable early estimates. Never claim zero before completion.
        return std::max<uint64_t>(1,static_cast<uint64_t>(std::min(86400.0,seconds+0.999)));
    }
private:
    uint64_t sampleTime=0,lastMovement=0,latest=0,sampleBytes=0;
    unsigned samples=0;
    double msPerByte=0;
};
