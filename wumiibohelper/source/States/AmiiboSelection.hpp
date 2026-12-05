#pragma once
#include <vector>
#include <string>
#include <optional>
#include <utility>
#include "../ui.hpp"

class AmiiboSelection : public ui::State {
public:
    ~AmiiboSelection() override = default;
    std::optional<ui::States> HandleEvent() override;
    void OnStateEnter(App* app) override;
    void OnStateExit(App* app) override;
    void RenderLoop() override;
private:
    void BuildView();
    void BuildFolders();
    void OpenFolder();
    void Jump(int group);
    void LoadSelectedImage();
    void UpdateStatus();
    void Search();
    int SelectedIndex() const;
    void Move(int delta, bool wrap);
    std::vector<std::pair<std::string,std::string>> m_amiibos;
    std::vector<int> m_view;
    int m_jump[41]{};
    int m_selected = 0, m_top = 0, m_imageIndex = -2;
    int m_series = -1, m_indexPage = 0;
    bool m_folderMode = true;
    std::vector<int> m_folders;
    std::vector<C2D_Text> m_folderTexts;
    C2D_Text m_indexTexts[41]{},m_indexHeader[3]{};
    C2D_TextBuf m_indexBuf = nullptr;
    std::string m_query, m_status;
    bool m_touching = false;
    int m_folderCursor = 0;
    u64 m_lastMove = 0;
    C2D_TextBuf m_names = nullptr, m_info = nullptr;
    std::vector<C2D_Text> m_optiontexts;
    C2D_Text m_title{},m_details{},m_help{},m_empty{};
    C2D_SpriteSheet m_sheet = nullptr;
};
