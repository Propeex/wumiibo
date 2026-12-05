#include "../source/ScanLifecycle.h"
#include <cassert>
int main(){
    ScanLifecycle s;
    assert(!s.Announce()&&!s.NeedsResetOnStart());
    s.Select();assert(!s.NeedsResetOnStart());
    assert(s.Announce()&&s.Presented());assert(!s.Announce());
    assert(s.NeedsResetOnStart());s.End();
    assert(!s.Announce()&&!s.Presented());
    s.Select();assert(s.Announce());s.End();
    s.Select();assert(s.Announce());assert(!s.Announce());
}
