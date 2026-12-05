#include "Download.hpp"
#include "../app.hpp"
#include "../Utils/UpdateManager.hpp"
#include "../Utils/ImageCache.hpp"
void Download::OnStateEnter(App* app){
    m_recovery=app->IsRecovery();m_database=app->IsDatabaseUpdate();m_images=app->IsImageUpdate();
    m_running=m_attempted=m_installing=m_ready=m_exitRequested=m_applied=false;
    m_cancel.store(false);m_rendered.clear();m_buf=C2D_TextBufNew(1500);
    if(m_recovery){
        SetString(Utils::Updates::HasRollback()?"중단된 업데이트 복원\nA: 이전 버전 복구  B: 종료":
            Utils::Updates::HasPendingProgram()?"검증된 프로그램 설치\n기존 CIA 및 모듈 백업 후 설치\nA: 시작  B: 종료":"설치 대기 중인 업데이트 없음\nB: 종료");
    }else SetString(m_images?"이미지 관리 (선택)\n누락 이미지만 준비합니다.\nA: 시작  B: 돌아가기":m_database?"데이터베이스 업데이트\nGitHub 한국어판 전용\nA: 확인  B: 돌아가기":"프로그램 업데이트\nGitHub 한국어판 전용\nA: 확인  B: 돌아가기");
}
void Download::SetString(const std::string& str){LightLock_Lock(&m_lock);m_message=str;LightLock_Unlock(&m_lock);}
std::optional<ui::States> Download::HandleEvent(){
    if(m_running&&worker.IsDone()){
        worker.Join();m_running=false;
        if(m_installing){m_installing=false;m_applied=true;aptSetHomeAllowed(true);aptSetSleepAllowed(true);}
        else if(!m_images&&!m_database&&!m_recovery&&!m_cancel.load())m_ready=Utils::Updates::HasPendingProgram();
    }
    const u32 keys=hidKeysDown();
    if(keys&KEY_B){
        if(m_running){if(!m_installing){m_cancel.store(true);SetString("취소 중...");}return {};}
        if(m_recovery||m_applied){m_exitRequested=true;return {};}
        return ui::MainMenu;
    }
    if(m_running||!(keys&KEY_A)||m_applied)return {};
    bool install=m_recovery||m_ready;
    if(m_attempted&&!install)return {};
    if(m_recovery&&!Utils::Updates::HasPendingProgram()&&!Utils::Updates::HasRollback())return {};
    m_attempted=true;m_installing=install;
    if(install){aptSetHomeAllowed(false);aptSetSleepAllowed(false);}
    m_running=worker.CreateThread([](Download& self){
        auto status=[&](const std::string& s){self.SetString(s);};
        auto cancel=[&]{return self.m_cancel.load();};
        std::string result=self.m_installing?Utils::Updates::ApplyProgram(status):
            self.m_images?(Utils::Images::Sync(cancel,status,true)?"이미지 준비 완료":cancel()?"이미지 관리 취소":"일부 이미지 미준비\n아미보 사용에는 영향 없음"):
            self.m_database?Utils::Updates::UpdateDatabase(cancel,status):Utils::Updates::StageProgram(cancel,status);
        const bool ready=!self.m_installing&&!self.m_images&&!self.m_database&&Utils::Updates::HasPendingProgram()&&!cancel();
        self.SetString(result+(ready?"":self.m_installing?"\nB: 종료":"\nB: 돌아가기"));
    },*this);
    if(!m_running){m_installing=false;SetString("작업 시작 실패\nB: 돌아가기");aptSetHomeAllowed(true);aptSetSleepAllowed(true);}
    return {};
}
void Download::OnStateExit(App*){
    m_cancel.store(true);worker.Join();aptSetHomeAllowed(true);aptSetSleepAllowed(true);
    C2D_TextBufDelete(m_buf);m_buf=nullptr;
}
void Download::RenderLoop(){
    auto top=ui::g_RenderTarget.GetRenderTarget(ui::Top),bottom=ui::g_RenderTarget.GetRenderTarget(ui::Bottom);
    auto bg=C2D_Color32(236,240,241,255);
    C2D_SceneBegin(top);C2D_TargetClear(top,bg);ui::Elements::DrawBars(ui::Top);
    ui::Elements::Icon::GetInstance().DrawIconInMiddle(ui::Top);
    C2D_SceneBegin(bottom);C2D_TargetClear(bottom,bg);ui::Elements::DrawBars(ui::Bottom);
    LightLock_Lock(&m_lock);auto msg=m_message;LightLock_Unlock(&m_lock);
    if(msg!=m_rendered){m_rendered=msg;C2D_TextBufClear(m_buf);ui::ParseText(&m_text,m_buf,msg.c_str());C2D_TextOptimize(&m_text);}
    C2D_DrawText(&m_text,C2D_AlignCenter,160,50,1,.46f,.46f);
}
