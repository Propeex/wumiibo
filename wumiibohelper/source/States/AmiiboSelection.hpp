#pragma once
#include <vector>
#include <string>
#include <optional>
#include <utility>
#include "../ui.hpp"
#include "../workerthread.hpp"
#include "../threadsafequeue.hpp"

class AmiiboSelection : public ui::State{
    public:
        AmiiboSelection();
        ~AmiiboSelection() override;
        std::optional<ui::States> HandleEvent() override;
        void OnStateEnter(App *app) override;
        void OnStateExit(App *app) override;
        void RenderLoop() override;

            void LoadSelectedImage();
        void SetString(const std::string &str);
    private:
        int m_page = 0, m_prevpage = 0;
        int m_selected = 0;
        uint64_t m_tid = 0;
        std::vector<std::pair<std::string, std::string>> m_amiibos;
        LightEvent m_event;
 
        std::string m_message;
        /* UI */
        LightLock m_lock;
        C2D_TextBuf m_textbuf, m_statusbuf;
        std::vector<C2D_Text> m_optiontexts;
        std::vector<C2D_Text> m_pagestexts;
        std::vector<C2D_Text> m_extrastexts;
        std::vector<C2D_Text> m_gameseriestext;
        std::vector<C2D_Text> m_amiibotypetext;
        C2D_SpriteSheet m_sheet = nullptr;
};