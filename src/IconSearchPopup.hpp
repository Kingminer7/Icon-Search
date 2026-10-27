#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/Enums.hpp>

#include <string>
#include <optional>
#include <vector>
#include <utility>

// TODO
// #define MORE_ICONS_EVENTS
// #include <hiimjustin000.more_icons/include/MoreIcons.hpp>

struct Search {
    std::string query;
    std::vector<IconType> types;
    std::optional<bool> unlocked = std::nullopt;
    int page = 0;
    int pageSize = 84;
};

struct SearchResult {
    IconType type;
    int id;
    std::string desc;
    std::string game;
    std::string achievement;
    std::string name;
    bool isMoreIcons = false;
    [[nodiscard]] bool isUnlocked() const;
};

class IconSearchPopup : public geode::Popup {
protected:
    bool init(GJGarageLayer* garage);
    void keyDown(cocos2d::enumKeyCodes key, double ts) override;

    std::vector<SearchResult> m_candidates;
    std::vector<std::pair<SearchResult, int>> m_results;
    GJGarageLayer* m_garage = nullptr;
    cocos2d::CCMenu* m_menu = nullptr;
    geode::TextInput* m_input = nullptr;
    geode::Button* m_prev = nullptr;
    geode::Button* m_next = nullptr;
    geode::Label* m_countLab = nullptr;
    std::map<IconType, cocos2d::CCSprite*> m_selectIcons = {};
public:
    void updateNodes();
    void updateResults();
    void getCandidates();
    // void loadMoreIconsCandidates(); TODO
    void addCandidate(IconType type, int id);
    // void addMICandidate(IconType type, IconInfo* info); TODO

    static IconSearchPopup* create(GJGarageLayer* garage);

    Search m_search;
};

class IconSearchFilterPopup : public geode::Popup {
protected:
    bool init(IconSearchPopup* parent);

    IconSearchPopup* m_parent = nullptr;
public:
    void onClose(CCObject* sender) override;

    static IconSearchFilterPopup* create(IconSearchPopup* parent);
};
