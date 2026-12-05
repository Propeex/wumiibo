#include "../wumiibohelper/source/Utils/UpdateEta.hpp"
#include <cassert>
int main(){
    UpdateEta eta(0);
    assert(!eta.Ready(0));
    eta.Observe(1000,1000);
    assert(!eta.Ready(1000));
    eta.Observe(2000,2000);
    assert(eta.Ready(2000)&&eta.Seconds(10000,2000)==8);
    eta.Observe(2200,2000);
    assert(eta.Seconds(10000,2000)==8);
    assert(eta.Stalled(7000)&&!eta.Ready(7000));
    eta.Observe(8000,3000);
    assert(eta.Ready(8000)&&eta.Seconds(10000,3000)>7);
    assert(eta.Seconds(10000,10000)==0&&eta.Seconds(10000,9999)>=1);
    UpdateEta clock(1000);
    clock.Observe(500,100);
    assert(!clock.Ready(500));
}
