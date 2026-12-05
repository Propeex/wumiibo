#pragma once
namespace Utils::Updates {
enum class InstallOutcome { Refused, AwaitingBoot, Restored, RecoveryNeeded };
// The commit journal is the point after which an error requires rollback.
// Before this boundary, nothing installed is modified.
template<class Backup,class Module,class Install,class Verify,class Restore>
InstallOutcome RunTransaction(Backup backup,Module module,Install install,Verify verify,Restore restore){
    if(!backup())return InstallOutcome::Refused;
    if(module()&&install()&&verify())return InstallOutcome::AwaitingBoot;
    return restore()?InstallOutcome::Restored:InstallOutcome::RecoveryNeeded;
}
enum class BootDecision { Normal, Confirm, Recover };
inline BootDecision DecideBoot(bool journal,bool valid,bool nextVersion,bool moduleValid,bool homebrew){
    if(!journal)return BootDecision::Normal;
    return valid&&nextVersion&&moduleValid&&!homebrew?BootDecision::Confirm:BootDecision::Recover;
}
}
