#include "IconSearchPopup.hpp"
#include "Geode/loader/Loader.hpp"

#include <algorithm>
#include <utility>
#include <cue/PlayerIcon.hpp>
#include <cue/DropdownNode.hpp>

#include <emerald/Prelude.hpp>
#include <emerald/utils/Settings.hpp>
#include <emerald/utils/IDs.hpp>
#include <emerald/make/Make.hpp>

using namespace geode::prelude;
using namespace emerald::prelude;

bool isItemUnlocked(UnlockType type, int id) {
    auto gsm = GameStatsManager::sharedState();
    auto item = gsm->getStoreItem(id, static_cast<int>(type));
    auto chest = gsm->getSecretChestForItem(id, type);
    if ((item && gsm->isStoreItemUnlocked(item->m_index)) || (chest > 0 && gsm->isSecretChestUnlocked(chest))) {
        return true;
    }
    auto chestKey = gsm->getSpecialChestKeyForItem(id, type);
    if (chestKey) {
        return gsm->isSpecialChestUnlocked(std::string(chestKey->getCString()));
    }
    return false;
}

bool isIconUnlocked(int id, IconType type) {
    if (type == IconType::Cube && id < 5)return true;
    if (id < 2) return true;

    auto gm = GameManager::get();

    auto key = gm->iconKey(id, type);
    auto val = typeinfo_cast<CCString*>(gm->m_valueKeeper->valueForKey(key))->boolValue();
    if (val) return true;
    auto utype = gm->iconTypeToUnlockType(type);
    return isItemUnlocked(utype, id);
}

bool SearchResult::isUnlocked() const {
    const auto gsm = GameStatsManager::get();
    const auto gm = GameManager::get();
    if (isMoreIcons) return true;
    if (type == IconType::Item) return gsm->isItemUnlocked(gm->iconTypeToUnlockType(type), id);
    return isIconUnlocked(id, type);
}

bool IconSearchPopup::init(GJGarageLayer* garage) {
    if (!Popup::init(400, 280, "GE_square02.png"_gode)) return false;
    setID("IconSearchPopup"_spr);
    m_bgSprite->setZOrder(-2);
    setCloseButtonSpr(CircleButtonSprite::createWithSpriteFrameName("close.png"_gode, .85f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium), .8f);

    m_garage = garage;
    getCandidates();

    Make<CCNode>::create()
        .id("top-menu")
        .size(360, 30)
        .anchor(.5, .5)
        .children(
            Make<Button>::createNode(Make<CCSprite>::createFrameName("GJ_filterIcon_001.png")
                .intoParentAtPos(CCSprite::create("GE_button_05.png"_gode), Anchor::Center)
                .layout(AnchorLayout::create())
                .scale(.75f),
                [this](auto) {
                    IconSearchFilterPopup::create(this)->show();
                })
                .id("filter-btn"),
            Make<TextInput>::create(280, "Search Icons...")
                .store(m_input)
                .id("search-input")
                .filter(CommonFilter::Any)
                .setOnInput([this](auto str) {
                    m_search.query = std::move(str);
                }),
            Make<Button>::createNode(Make<CCSprite>::createFrameName("search.png"_spr)
                .intoParentAtPos(CCSprite::create("GE_button_05.png"_gode), Anchor::Center)
                .layout(AnchorLayout::create())
                .scale(.75f),
                [this](auto) {
                    updateNodes();
                })
                .id("search-btn")
        )
        .layout(Make<RowLayout>::create()
            .autoScale(false)
            .align(AxisAlignment::Between))
        .parentAtPos(m_mainLayer, Anchor::Top, {0, -30});

    // yeah this ones still a menu cause rob relies on a certain CCMISE m_iconType member
    m_menu = Make<CCMenu>::create()
        .id("search-menu")
        .size({355, 205})
        .anchor(.5, .5)
        .layout(Make<RowLayout>::create()
            .growCross(true)
            .crossAlign(AxisAlignment::End)
            .crossOverflow(false)
            .gap(2))
        .parentAtPos(m_mainLayer, Anchor::Center, {0, -20});

    Make<NineSlice>::create("square02_001.png")
        .id("search-bg")
        .zOrder(-1)
        .opacity(72)
        .size(m_menu->getContentSize() + CCSize{5, 5})
        .parentAtPos(m_mainLayer, Anchor::Center, CCPoint{0, -20});

    Make<Button>::createFrameName("GJ_arrow_02_001.png", [this](auto) {
        m_search.page--;
        updateNodes();
    })
        .store(m_prev)
        .id("prev-btn")
        .visible(false)
        .parentAtPos(m_buttonMenu, Anchor::Left, {-20, -15});

    Make<Button>::createFrameName("GJ_arrow_02_001.png", [this](auto) {
        m_search.page++;
        updateNodes();
    })
        .store(m_next)
        .id("next-btn")
        .visible(false)
        .withDisplayNode([](auto node) {
            typeinfo_cast<CCSprite*>(*node)->setFlipX(true);
        })
        .parentAtPos(m_buttonMenu, Anchor::Right, {20, -15});

    m_countLab = Make<Label>::create("Showing 69 of 420 results", "bigFont.fnt")
        .id("count-label")
        .opacity(127)
        .scale(.3f)
        .anchor(1, 0)
        .parentAtPos(m_mainLayer, Anchor::BottomRight, {-3, 5});

    updateNodes();

    addEventListener(KeyboardInputEvent(KEY_Escape), [this](auto& data) {
        if (m_input->isFocused()) {
            m_input->unfocus();
            return ListenerResult::Stop;
        }
        return ListenerResult::Propagate;
    }, Priority::VeryLate);

    return true;
}

void IconSearchPopup::keyDown(enumKeyCodes key, double ts) {
    if (key == KEY_Enter) {
        updateNodes();
        m_input->unfocus();
        return;
    }
    Popup::keyDown(key, ts);
}

std::string iconTypeToString(const IconType type) {
    switch (type) {
        case IconType::Cube:
            return "Cube";
        case IconType::Ship:
            return "Ship";
        case IconType::Ball:
            return "Ball";
        case IconType::Ufo:
            return "Ufo";
        case IconType::Wave:
            return "Wave";
        case IconType::Robot:
            return "Robot";
        case IconType::Spider:
            return "Spider";
        case IconType::Swing:
            return "Swing";
        case IconType::Jetpack:
            return "Jetpack";
        case IconType::DeathEffect:
            return "Death Effect";
        case IconType::Special:
            return "Trail";
        case IconType::Item:
            return "Item";
        case IconType::ShipFire:
            return "Ship Fire";
    }
    return "Unknown";
}

inline std::map<IconType, std::pair<int, IconInfo*>> selectedIcons() {
    std::map<IconType, std::pair<int, IconInfo*>> res = {};
    auto gm = GameManager::get();

    if (auto miSel = more_icons::activeIcon(IconType::Cube)) {
        res.insert({IconType::Cube, {-1, miSel}});
    } else {
        res.insert({IconType::Cube, {gm->m_playerFrame, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Ship)) {
        res.insert({IconType::Ship, {-1, miSel}});
    } else {
        res.insert({IconType::Ship, {gm->m_playerShip, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Ball)) {
        res.insert({IconType::Ball, {-1, miSel}});
    } else {
        res.insert({IconType::Ball, {gm->m_playerBall, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Ufo)) {
        res.insert({IconType::Ufo, {-1, miSel}});
    } else {
        res.insert({IconType::Ufo, {gm->m_playerBird, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Wave)) {
        res.insert({IconType::Wave, {-1, miSel}});
    } else {
        res.insert({IconType::Wave, {gm->m_playerDart, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Robot)) {
        res.insert({IconType::Robot, {-1, miSel}});
    } else {
        res.insert({IconType::Robot, {gm->m_playerRobot, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Spider)) {
        res.insert({IconType::Spider, {-1, miSel}});
    } else {
        res.insert({IconType::Spider, {gm->m_playerSpider, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Swing)) {
        res.insert({IconType::Swing, {-1, miSel}});
    } else {
        res.insert({IconType::Swing, {gm->m_playerSwing, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Special)) {
        res.insert({IconType::Special, {-1, miSel}});
    } else {
        res.insert({IconType::Special, {gm->m_playerStreak, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::DeathEffect)) {
        res.insert({IconType::DeathEffect, {-1, miSel}});
    } else {
        res.insert({IconType::DeathEffect, {gm->m_playerDeathEffect, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::ShipFire)) {
        res.insert({IconType::ShipFire, {-1, miSel}});
    } else {
        res.insert({IconType::ShipFire, {gm->m_playerShipFire, nullptr}});
    }

    if (auto miSel = more_icons::activeIcon(IconType::Jetpack)) {
        res.insert({IconType::Jetpack, {-1, miSel}});
    } else {
        res.insert({IconType::Jetpack, {gm->m_playerJetpack, nullptr}});
    }

    return res;
}

void IconSearchPopup::updateNodes() {
    updateResults();
    m_menu->removeAllChildren();
    m_selectIcons.clear();
    if (m_search.page < 0) m_search.page = 0;
    if (m_search.page * m_search.pageSize > m_results.size()) m_search.page = m_results.size() / m_search.pageSize;
    const auto& sel = selectedIcons();
    for (int i = m_search.page * m_search.pageSize; i < (m_search.page + 1) * m_search.pageSize; i++) {
        if (i >= m_results.size()) break;
        auto c = m_results[i].first;
        CCSprite* sprite;
        switch (c.type) {
            case IconType::Special: {
                if (!c.isMoreIcons) {
                    sprite = CCSprite::createWithSpriteFrameName(fmt::format("player_special_{:02}_001.png", c.id).c_str());
                } else {
                    sprite = CCSprite::create(more_icons::getIcon(c.name, c.type)->getTexture().c_str());
                }
                sprite->setScale(.9f);
                break;
            }
            case IconType::DeathEffect: {
                sprite = CCSprite::createWithSpriteFrameName(fmt::format("explosionIcon_{:02}_001.png", c.id).c_str());
                sprite->setScale(.9f);
                break;
            }
            case IconType::Item: {
                if (c.id > 5 && c.id < 16) {
                    sprite = GJPathSprite::create(c.id - 5);
                    sprite->setScale(30 / std::max(sprite->getContentHeight(), sprite->getContentWidth()));
                    break;
                }
                sprite = CCSprite::createWithSpriteFrameName(fmt::format("gjItem_{:02}_001.png", c.id).c_str());
                sprite->setScale(30 / std::max(sprite->getContentHeight(), sprite->getContentWidth()));
                break;
            }
            case IconType::ShipFire: {
                sprite = CCSprite::createWithSpriteFrameName(fmt::format("shipfireIcon_{:02}_001.png", c.id).c_str());
                break;
            }
            default: {
                // TODO: Colorful icons compat?
                auto is = cue::PlayerIcon::create({
                    .type = c.type,
                    .id = c.id,
                    .color1 = 17,
                    .color2 = 12,
                });
                if (c.isMoreIcons) {
                    more_icons::updateSimplePlayer(is, more_icons::getIcon(c.name, c.type));
                    is->m_firstLayer->setPosition(is->getContentSize() / 2);
                }
                if (c.type == IconType::Ship || c.type == IconType::Robot || c.type == IconType::Spider || c.type == IconType::Jetpack) {
                    is->setScale(.65f);
                } else if (c.type == IconType::Ufo) {
                    is->m_firstLayer->setPosition(CCPoint{is->m_firstLayer->getPositionX(), 7.75});
                    is->setScale(.75);
                } else if (c.type == IconType::Swing) {
                    is->setScale(.75f);
                } else {
                    is->setScale(.85f);
                }
                sprite = is;
            }
        }
        // this one actually has to be CCMISE because rob added a whole member just for icon type. What a genius.
        auto btn = Make<CCMenuItemSpriteExtra>::createCB(sprite, [this, c](auto btn) {
            if (c.isMoreIcons) {
                if (more_icons::activeIcon(c.type) == more_icons::getIcon(c.name, c.type)) {
                    more_icons::createInfoPopup(more_icons::getIcon(c.name, c.type))->show();
                }
                else {
                    if (auto spr = Ref(m_selectIcons[c.type])) {
                        spr->removeFromParentAndCleanup(false);
                        btn->addChildAtPosition(spr, Anchor::Center, {0, 0}, false);
                    } else {
                        spr = Make<CCSprite>::createFrameName("GJ_select_001.png")
                            .id(iconTypeToString(c.type) + "-select-sprite")
                            .scale(.9f)
                            .parentAtPos(btn, Anchor::Center, {0, 0}, false);
                        m_selectIcons[c.type] = spr;
                    }
                    more_icons::setIcon(more_icons::getIcon(c.name, c.type), c.type);
                    more_icons::updateSimplePlayer(m_garage->m_playerObject, c.type);
                    // this is to sync up the vanilla cursor icon(s)
                    auto type = m_garage->m_iconType;
                    m_garage->selectTab(type);
                }
            } else {
                auto gm = GameManager::get();
                if (!c.isUnlocked() && !getSettingFast<"icon-hack", bool>()) return ItemInfoPopup::create(c.id, GameManager::get()->iconTypeToUnlockType(c.type))->show();
                bool wasMI = more_icons::activeIcon(c.type);
                if (wasMI) {
                    more_icons::setIcon(nullptr, c.type);
                }
                SeedValueRSV* member = nullptr;
                switch (c.type) {
                    case IconType::Cube:
                        member = &gm->m_playerFrame;
                        break;
                    case IconType::Ship:
                        member = &gm->m_playerShip;
                        break;
                    case IconType::Ball:
                        member = &gm->m_playerBall;
                        break;
                    case IconType::Ufo:
                        member = &gm->m_playerBird;
                        break;
                    case IconType::Wave:
                        member = &gm->m_playerDart;
                        break;
                    case IconType::Robot:
                        member = &gm->m_playerRobot;
                        break;
                    case IconType::Spider:
                        member = &gm->m_playerSpider;
                        break;
                    case IconType::Swing:
                        member = &gm->m_playerSwing;
                        break;
                    case IconType::Jetpack:
                        member = &gm->m_playerJetpack;
                        break;
                    case IconType::DeathEffect:
                        member = &gm->m_playerDeathEffect;
                        break;
                    case IconType::Special:
                        member = &gm->m_playerStreak;
                        break;
                    case IconType::Item:
                        break;
                    case IconType::ShipFire:
                        member = &gm->m_playerShipFire;
                        break;
                }
                if (!member) {
                    auto po = ItemInfoPopup::create(c.id, GameManager::get()->iconTypeToUnlockType(c.type));
                    Make<Label>::create("Icon Search cannot handle selecting items, sorry!", "bigFont.fnt")
                        .opacity(75)
                        .scale(.4f)
                        .id("item-select-warning"_spr)
                        .parentAtPos(po->m_mainLayer, Anchor::Center, {0, -125}, false);
                    po->show();
                    return;
                }
                if (auto spr = Ref(m_selectIcons[c.type])) {
                    spr->removeFromParentAndCleanup(false);
                    btn->addChildAtPosition(spr, Anchor::Center, {0, 0}, false);
                } else {
                    spr = Make<CCSprite>::createFrameName("GJ_select_001.png")
                        .id(iconTypeToString(c.type) + "-select-sprite")
                        .scale(.9f)
                        .parentAtPos(btn, Anchor::Center, {0, 0}, false);
                    m_selectIcons[c.type] = spr;
                }
                if (*member == c.id) {
                    if (!wasMI) {
                        ItemInfoPopup::create(c.id, GameManager::get()->iconTypeToUnlockType(c.type))->show();
                    } else {
                        m_garage->m_playerObject->updatePlayerFrame(c.id, c.type);
                        gm->m_playerIconType = c.type;
                        m_garage->m_selectedIconType = c.type;
                    }
                } else {
                    *member = c.id;
                    switch (c.type) {
                        case IconType::Cube:
                        case IconType::Ball:
                        case IconType::Ship:
                        case IconType::Ufo:
                        case IconType::Wave:
                        case IconType::Robot:
                        case IconType::Spider:
                        case IconType::Swing:
                        case IconType::Jetpack:
                            m_garage->m_playerObject->updatePlayerFrame(c.id, c.type);
                            gm->m_playerIconType = c.type;
                            m_garage->m_selectedIconType = c.type;
                            break;
                        default: break;
                    }
                }
                // this is to sync up the vanilla cursor icon(s)
                auto type = m_garage->m_iconType;
                m_garage->selectTab(type);
            }
        })
            .tag(c.id)
            .size(30, 30)
            .id(fmt::format("{}-{}", iconTypeToString(c.type), c.id))
            .parent(m_menu);
        btn->m_iconType = c.type;
        sprite->setPosition({15, 15});
        if (!c.isUnlocked() && !getSettingFast<"icon-hack", bool>())
            Make<CCSprite>::createFrameName("GJ_lockGray_001.png")
                .scale(.8f)
                .opacity(200)
                .id("lock-sprite")
                .zOrder(1)
                .parentAtPos(btn, Anchor::Center, {0, 0}, false);

        if (c.type == IconType::Item) continue;
        auto p = sel.at(c.type);
        if ((c.isMoreIcons && p.second == more_icons::getIcon(c.name, c.type)) || (!c.isMoreIcons && c.id == p.first)) {
            m_selectIcons.insert({c.type,
                Make<CCSprite>::createFrameName("GJ_select_001.png")
                    .id(iconTypeToString(c.type) + "-select-sprite")
                    .scale(.9f)
                    .parentAtPos(btn, Anchor::Center, {0, 0}, false)
            });
        }
    }

    m_menu->updateLayout();
    m_countLab->setString(fmt::format("Showing {} of {} results", m_menu->getChildrenCount(), m_results.size()).c_str());
    m_prev->setVisible(m_search.page > 0);
    m_next->setVisible(m_search.page < m_results.size() / m_search.pageSize);
}

static bool isUnlockedByDefault(const int id, const IconType type) {
    if (type == IconType::Cube) {
        return id < 5;
    }
    return id < 2;
}

static int getResultMatch(const SearchResult& candidate, std::string_view search) {
    if (search.empty()) return 0;
    const auto idStr = numToString(candidate.id);
    if (idStr == search) return 0; // exact num

    // Made this MI only cause it was kinda annoying
    if (candidate.isMoreIcons && idStr.starts_with(search)) return 1; // prefix num

    if (candidate.name == search) // exact name
        return 2;

    if (candidate.name.starts_with(search)) // prefix name
        return 3;

    if (candidate.desc == search) // exact desc
        return 29;

    if (candidate.desc.starts_with(search)) // prefix desc
        return 30;

    if (candidate.achievement == search) // exact achievement
        return 36;

    if (candidate.achievement.starts_with(search)) // prefix achievement
        return 37;

    if (candidate.game == search) // exact game
        return 63;

    if (candidate.game.starts_with(search)) // prefix game
        return 64;

    // fuzzy desc
    // modified code from eclipse that spaghett added (thanks prevter for sending)
#define fuzzy(type, bonus) const auto type##It = std::ranges::search( \
    candidate.type, search, \
    [](const char a, const char b) { \
        return a == std::tolower(b); \
    } \
    ).begin(); \
    if (type##It != candidate.type.end()) \
        return bonus + type##It - candidate.type.begin();

    fuzzy(name, 4)
    fuzzy(desc, 31)
    fuzzy(achievement, 38)

#undef fuzzy

    return -1;
}

void IconSearchPopup::updateResults() {
    m_results.clear();
    const auto& lower = string::toLower(m_search.query);
    for (const auto& candidate : m_candidates) {
        if (m_search.unlocked != std::nullopt && candidate.isUnlocked() != m_search.unlocked) continue;
        if (!m_search.types.empty() && !std::ranges::contains(m_search.types, candidate.type)) continue;

        int score = getResultMatch(candidate, lower);
        if (score < 0)continue;

        const auto it = std::ranges::upper_bound(m_results, score,{}, [](auto const& c) {
             return c.second;
         });

        m_results.insert(it, {candidate, score});
    }
}

void IconSearchPopup::getCandidates() {
    m_candidates.clear();
    auto gm = GameManager::sharedState();
    for (IconType type : {
             IconType::Cube, IconType::Ship, IconType::Ball, IconType::Ufo, IconType::Wave, IconType::Robot,
             IconType::Spider, IconType::Swing, IconType::Jetpack, IconType::DeathEffect, IconType::Special,
             IconType::ShipFire
         }) {
        auto count = gm->countForType(type);
        for (int id = 1; id <= count; id++) {
            addCandidate(type, id);
        }
    }
    for (int i = 1; i <= 20; i++) {
        addCandidate(IconType::Item, i);
    }
    log::debug("Loaded {} vanilla search candidates.", m_candidates.size());
    loadMoreIconsCandidates();
}

void IconSearchPopup::loadMoreIconsCandidates() {
    if (!Loader::get()->isModLoaded("hiimjustin000.more_icons")) return;
    int added = 0;
    for (auto [type, iconList] : more_icons::getAllIcons()) {
        for (IconInfo& icon : iconList) {
            addMICandidate(type, &icon);
            added++;
        }
    }
    log::debug("Loaded {} more icons candidates", added);
}

void IconSearchPopup::addMICandidate(IconType type, IconInfo* info) {
    auto res = SearchResult{
        .type = type,
        .id = -1,
        .desc = "added by the more icons mod",
        .game = "more icons",
        .achievement = info->getPackName(),
        .name = info->getName(),
        .isMoreIcons = true,
    };

    /* unlock states
     * 0 = default OR 2.21
     * 1 = descriptionForUnlock
     * 2 = secret chest
     * 3 = special chest
     * 4 = shop
     * 5 = scratch
     * 6 = community shop
     * 7 = mechanic
     * 8 = diamond shop
     */

    /* achievement limits? (AchievementManager::limitForAchievement)
     * 0 = generic?
     * 1 = full?
     * 2 = world
     * 3 = subzero
     * 4 = meltdown
     */

    m_candidates.push_back(std::move(res));
}

void IconSearchPopup::addCandidate(IconType type, int id) {
    auto gm = GameManager::sharedState();
    auto gsm = GameStatsManager::sharedState();
    auto am = AchievementManager::sharedState();
    auto ut = gm->iconTypeToUnlockType(type);
    auto res = SearchResult{
        .type = type,
        .id = id,
        .name = string::toLower(ItemInfoPopup::nameForUnlockType(id, ut)),
    };

    /* unlock states
     * 0 = default OR 2.21
     * 1 = descriptionForUnlock
     * 2 = secret chest
     * 3 = special chest
     * 4 = shop
     * 5 = scratch
     * 6 = community shop
     * 7 = mechanic
     * 8 = diamond shop
     */

    switch (gsm->getItemUnlockState(id, ut)) {
        case 0:
            if (isUnlockedByDefault(id, type)) res.desc = "unlocked by default";
            else res.desc = "unlocked in 2.21";
            break;
        case 1:
            res.desc = string::toLower(GJGarageLayer::descriptionForUnlock(id, ut));
            break;
        case 2:
            res.desc = "find this in a secret chest";
            break;
        case 3:
            res.desc = "find this in a special chest";
            break;
        case 4:
            res.desc = "buy this in the regular shop";
            break;
        case 5:
            res.desc = "buy this in the secret shop";
            break;
        case 6:
            res.desc = "buy this in the community shop";
            break;
        case 7:
            res.desc = "buy this in the mechanic shop";
            break;
        case 8:
            res.desc = "buy this in the diamond shop";
            break;
        default:
            break;
    }
    /* achievement limits? (AchievementManager::limitForAchievement)
     * 0 = generic?
     * 1 = full?
     * 2 = world
     * 3 = subzero
     * 4 = meltdown
     */

    auto achieve = am->achievementForUnlock(id, ut);
    if (!achieve.empty()) {
        if (auto data = static_cast<CCDictionary*>(am->m_platformAchievements->objectForKey(achieve)))
            res.achievement = string::toLower(data->valueForKey("title")->getCString());
        auto limit = am->limitForAchievement(achieve);
        if (limit == 1) res.game = "full";
        if (limit == 2) res.game = "world";
        if (limit == 3) res.game = "subzero";
        if (limit == 4) res.game = "meltdown";
    }

    m_candidates.push_back(std::move(res));
}

IconSearchPopup* IconSearchPopup::create(GJGarageLayer* garage) {
    auto ret = new IconSearchPopup();
    if (ret->init(garage)) return ret->autorelease(), ret;
    return delete ret, ret;
}

bool IconSearchFilterPopup::init(IconSearchPopup* parent) {
    if (!Popup::init(250, 110, "GE_square02.png"_gode)) return false;
    setID("IconSearchPopup");
    setCloseButtonSpr(CircleButtonSprite::createWithSpriteFrameName("close.png"_gode, .85f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium), .8f);

    auto drop = Make<cue::DropdownNode>::create(ccColor4B{150, 150, 150, 255}, 120, 20, 40)
        .anchor(.5f, 1.f)
        .parentAtPos(m_mainLayer, Anchor::Center, {0.f, -20.f});
    auto all = *Make<Label>::create("All", "bigFont.fnt").scale(.6f);
    auto yes = *Make<Label>::create("Unlocked", "bigFont.fnt").scale(.6f);
    auto no = *Make<Label>::create("Locked", "bigFont.fnt").scale(.6f);
    if (parent->m_search.unlocked == std::nullopt) {
        drop->addCell(all);
        drop->addCell(yes);
        drop->addCell(no);
    } else if (parent->m_search.unlocked == true) {
        drop->addCell(yes);
        drop->addCell(all);
        drop->addCell(no);
    } else {
        drop->addCell(no);
        drop->addCell(all);
        drop->addCell(yes);
    }

    drop->setCallback([parent, all, yes](auto, auto node) {
        if (node == all) parent->m_search.unlocked = std::nullopt;
        else parent->m_search.unlocked = node == yes;
    });

    auto typeMenu = Make<CCNode>::create()
        .size({200, 30})
        .anchor(.5f, .5f)
        .ignoreAnchor(false)
        .layout(Make<RowLayout>::create()
            .growCross(true)
            .crossAlign(AxisAlignment::End)
            .crossOverflow(true)
            .gap(2))
        .parentAtPos(m_mainLayer, Anchor::Center, {0, 15});
    for (auto [type, hasToggleSprite, name, inSpriteSheet] : std::initializer_list<std::tuple<IconType, bool, std::string, bool>>{
             {IconType::Cube, true, "icon", true},
             {IconType::Ship, true, "ship", true},
             {IconType::Ball, true, "ball", true},
             {IconType::Ufo, true, "bird", true},
             {IconType::Wave, true, "dart", true},
             {IconType::Robot, true, "robot", true},
             {IconType::Spider, true, "spider", true},
             {IconType::Swing, true, "swing", true},
             {IconType::Jetpack, true, "jetpack", true},
             {IconType::DeathEffect, true, "explosion", true},
             {IconType::Special, true, "streak", true},
             {IconType::ShipFire, false, "shipfire03_002.png", false},
             {IconType::Item, false, "gjItem_04_001.png", true},
         }) {
        Toggler* btn;
        Toggler::ToggleCallback cb = [parent, type](auto, bool val) {
            if (val) parent->m_search.types.push_back(type);
            else std::erase(parent->m_search.types, type);
        };
        if (hasToggleSprite) {
            auto s1 = Make<CCSprite>::createFrameName(fmt::format("gj_{}Btn_off_001.png", name).c_str())
                .scale(.8f);
            auto s2 = Make<CCSprite>::createFrameName(fmt::format("gj_{}Btn_on_001.png", name).c_str())
                .scale(.8f);
            btn = Toggler::create(s1, s2, std::move(cb));
        } else {
            CCSprite* gs1;
            CCSprite* gs2;
            if (inSpriteSheet) {
                gs1 = CCSpriteGrayscale::createWithSpriteFrameName(name);
                gs2 = CCSpriteGrayscale::createWithSpriteFrameName(name);
            } else {
                gs1 = CCSpriteGrayscale::create(name);
                gs2 = CCSpriteGrayscale::create(name);
            }
            auto s1 = IconSelectButtonSprite::create(gs1, IconSelectBaseColor::Unselected);
            auto s2 = IconSelectButtonSprite::create(gs2, IconSelectBaseColor::Selected);
            gs1->setScale(gs1->getScale() * 1.25);
            gs2->setScale(gs2->getScale() * 1.25);
            s1->setScale(.8);
            s2->setScale(.8);
            btn = Toggler::create(s1, s2, std::move(cb));
        }
        btn->setToggled(std::ranges::contains(parent->m_search.types, type));
        typeMenu->addChild(btn);
    }
    typeMenu->updateLayout();

    m_parent = parent;
    return true;
}

IconSearchFilterPopup* IconSearchFilterPopup::create(IconSearchPopup* parent) {
    auto ret = new IconSearchFilterPopup();
    if (ret->init(parent)) return ret->autorelease(), ret;
    return delete ret, ret;
}

void IconSearchFilterPopup::onClose(CCObject* sender) {
    Popup::onClose(sender);
    m_parent->updateNodes();
}
