#include "app.hpp"
#include "Utils/UpdateManager.hpp"
int main(){
    // Recovery is optional Homebrew Launcher operation, never a second CIA.
    const bool recovery=envIsHomebrew()&&(Utils::Updates::HasRollback()||Utils::Updates::HasPendingProgram());
    App app;app.Intialize(recovery);app.RunLoop();app.Finalize();return 0;
}
