#pragma once
// A selection may be queued before scanning. Once presented, it is never
// reused by a subsequent scan. Data stays mounted during the current session.
class ScanLifecycle {
public:
    void Select() { pending=true; presented=false; }
    bool Announce() { if(!pending||presented)return false;presented=true;return true; }
    bool NeedsResetOnStart() const {return presented;}
    bool Presented() const {return presented;}
    void End() {pending=false;presented=false;}
private:
    bool pending=false,presented=false;
};
