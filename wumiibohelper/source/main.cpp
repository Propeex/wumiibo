#include "app.hpp"
#include "Utils/UpdateManager.hpp"
int main(){
    u32 pid=0;FS_ProgramInfo info{};
    const bool recovery=R_SUCCEEDED(svcGetProcessId(&pid,CUR_PROCESS_HANDLE))&&R_SUCCEEDED(FSUSER_GetProgramLaunchInfo(&info,pid))&&info.programId==Utils::Updates::kRecoveryTitle;
    App app;app.Intialize(recovery);app.RunLoop();app.Finalize();return 0;
}
