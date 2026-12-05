#include "../wumiibohelper/source/Utils/RegistrationEta.hpp"
#include <cassert>
int main(){
    RegistrationEta eta;
    eta.Reset(1000,0);
    eta.Observe(1500,1,9);assert(!eta.Ready());
    eta.Observe(2000,2,8);eta.Observe(2500,3,7);
    assert(eta.Ready());auto first=eta.Seconds(2500);
    assert(first==4);
    assert(eta.Seconds(3500)<=first);
    assert(eta.Seconds(99999)==1);
    eta.Observe(3500,4,6);assert(eta.Ready());
    eta.Reset(5000,10);assert(!eta.Ready());
    eta.Observe(6000,10,10);assert(!eta.Ready());
}
