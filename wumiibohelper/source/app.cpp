#include <cstdio>
#include <iostream>
#include <malloc.h>
#include "app.hpp"
#include "Utils/Misc.hpp"
#include "Utils/UpdateManager.hpp"

void App::Intialize(bool recovery){
    m_recovery=recovery;
    gfxInitDefault();
    romfsInit();
    amInit();
    m_recovery=recovery||Utils::Updates::NeedsRecoveryScreen();
    // Offline startup; network only for explicit updates.
    ui::Intialize();
    ChangeState(m_recovery?ui::Download:ui::Initial);
}

void App::Finalize(){
    m_gameselection.ReleaseGraphics();
    ui::Finalize();
    amExit();
    romfsExit();
    gfxExit();
}

void App::RunLoop(){
    while(aptMainLoop()){
        hidScanInput();
        if(!m_recovery && !m_download.BlocksExit() && (hidKeysDown() & KEY_START))
            break;
        if (!m_currstate) break;
        auto newstate = m_currstate->HandleEvent();
        if(m_currstate==&m_download&&m_download.ExitRequested())break;
        if(newstate.has_value()){
            if(m_recovery && newstate.value()==ui::MainMenu)break;
            ChangeState(newstate.value());
        }
        if (C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) {
            m_currstate->RenderLoop();
            C3D_FrameEnd(0);
        }
    }
    /* ChangeState() couldn't have been called already so we are safe */
    if(m_currstate) {
        m_currstate->OnStateExit(this);
        m_currstate = nullptr;
    }
}

void App::ChangeState(auto newstate){
    if(m_currstate) m_currstate->OnStateExit(this);
    switch(newstate){
        case ui::Initial:
            m_currstate = &m_initial;
            break;
        case ui::MainMenu:
            m_currstate = &m_mainmenu;
            break;
        case ui::Download:
            m_currstate = &m_download;
            break;
        case ui::GameSelection:
            m_currstate = &m_gameselection;
            break;
        case ui::AmiiboSelection:
            m_currstate = &m_amiiboselection;
            break;
        case ui::RegistryCheck:
            m_currstate = &m_registrycheck;
            break;
        case ui::ToggleState:
            m_currstate = &m_toggle;
            break;
    }
    m_currstate->OnStateEnter(this);
}