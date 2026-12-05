#include "../wumiibohelper/source/Utils/ProgramTransaction.hpp"
#include <cassert>
#include <string>
using namespace Utils::Updates;
int main(){
  for(int fail=0;fail<6;++fail){
    std::string calls;
    auto op=[&](char name,int id){calls+=name;return fail!=id;};
    auto r=RunTransaction([&]{return op('B',1);},[&]{return op('M',2);},[&]{return op('I',3);},[&]{return op('V',4);},[&]{calls+='R';return fail!=5;});
    if(fail==1){assert(r==InstallOutcome::Refused&&calls=="B");}
    if(fail==2){assert(r==InstallOutcome::Restored&&calls=="BMR");}
    if(fail==3){assert(r==InstallOutcome::Restored&&calls=="BMIR");}
    if(fail==4){assert(r==InstallOutcome::Restored&&calls=="BMIVR");}
    if(fail==0){assert(r==InstallOutcome::AwaitingBoot&&calls=="BMIV");}
  }
  assert(RunTransaction([]{return true;},[]{return false;},[]{return true;},[]{return true;},[]{return false;})==InstallOutcome::RecoveryNeeded);
  assert(DecideBoot(false,false,false,false,false)==BootDecision::Normal);
  assert(DecideBoot(true,true,true,true,false)==BootDecision::Confirm);
  assert(DecideBoot(true,true,true,true,true)==BootDecision::Recover);
  assert(DecideBoot(true,true,false,true,false)==BootDecision::Recover);
  assert(DecideBoot(true,false,true,true,false)==BootDecision::Recover);
  assert(DecideBoot(true,true,true,false,false)==BootDecision::Recover);
}
