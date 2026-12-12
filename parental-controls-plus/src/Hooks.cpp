#include <Geode/Geode.hpp>
#include <Geode/modify/OptionsLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/InfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/binding/LevelManagerDelegate.hpp>
#include "Config.hpp"
#include "ControlPanel.hpp"
#include "PinPopup.hpp"

using namespace geode::prelude;

// ------------------------------------------------------------------
// Replace the vanilla Parental Controls entry with Parental Controls Plus
// ------------------------------------------------------------------
class $modify(AlliePauseOptions, OptionsLayer) {
    void onParental(CCObject* sender) {
        allie::requirePin([] { ControlPanel::open(); });
    }
};

// ------------------------------------------------------------------
// Search screen: hide blocked buttons and refuse blocked searches
// ------------------------------------------------------------------
namespace {
    struct ButtonRule {
        char const* nodeId;
        char const* key;
    };

    constexpr ButtonRule kButtonRules[] = {
        {"most-downloaded-button", "mostdownloaded"},
        {"most-liked-button", "mostliked"},
        {"hyped-button", "hyped"},
        {"trending-button", "trending"},
        {"recent-button", "recent"},
        {"magic-button", "magic"},
        {"awarded-button", "awarded"},
        {"followed-button", "followed"},
        {"friends-button", "friends"},
        {"search-level-button", "textsearch"},
        {"search-user-button", "usersearch"},
        {"lists-button", "lists"},
    };

    void hideNode(CCNode* node) {
        if (!node) return;
        node->setVisible(false);
        if (auto item = typeinfo_cast<CCMenuItem*>(node)) item->setEnabled(false);
        if (auto parent = node->getParent()) parent->updateLayout();
    }
}

class $modify(AllieSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;

        for (auto const& rule : kButtonRules) {
            if (allie::blocked(rule.key)) {
                hideNode(this->getChildByIDRecursive(rule.nodeId));
            }
        }
        if (allie::blocked("textsearch") && allie::blocked("usersearch")) {
            hideNode(this->getChildByIDRecursive("search-bar"));
        }
        return true;
    }

    void onSearch(CCObject* sender) {
        if (allie::blocked("textsearch")) {
            allie::deny("Searching by name or ID");
            return;
        }
        if (m_searchInput && allie::containsBlockedWord(m_searchInput->getString())) {
            allie::deny("That search");
            return;
        }
        LevelSearchLayer::onSearch(sender);
    }

    void onSearchUser(CCObject* sender) {
        if (allie::blocked("usersearch")) {
            allie::deny("Searching for users");
            return;
        }
        if (m_searchInput && allie::containsBlockedWord(m_searchInput->getString())) {
            allie::deny("That search");
            return;
        }
        LevelSearchLayer::onSearchUser(sender);
    }
};

// ------------------------------------------------------------------
// Results: rated-only mode and word filter
// ------------------------------------------------------------------
class $modify(AllieBrowser, LevelBrowserLayer) {
    void loadLevelsFinished(CCArray* levels, char const* key, int type) {
        bool ratedOnly = allie::blocked("ratedonly");
        bool words = allie::hasWords();

        if (levels && m_searchObject && !allie::isLocalType(m_searchObject->m_searchType) && (ratedOnly || words)) {
            for (int i = static_cast<int>(levels->count()) - 1; i >= 0; --i) {
                auto level = typeinfo_cast<GJGameLevel*>(levels->objectAtIndex(i));
                if (!level) continue;

                bool drop = false;
                if (ratedOnly && level->m_stars.value() == 0) drop = true;
                if (!drop && words) {
                    if (allie::containsBlockedWord(level->m_levelName) ||
                        allie::containsBlockedWord(level->m_creatorName) ||
                        allie::containsBlockedWord(level->getUnpackedLevelDescription())) {
                        drop = true;
                    }
                }
                if (drop) levels->removeObjectAtIndex(i);
            }
        }

        LevelBrowserLayer::loadLevelsFinished(levels, key, type);
    }
};

// ------------------------------------------------------------------
// Network level: the real enforcement for search and uploads
// ------------------------------------------------------------------
class $modify(AllieManager, GameLevelManager) {
    void getOnlineLevels(GJSearchObject* object) {
        if (object) {
            auto type = object->m_searchType;
            bool refuse = allie::searchTypeBlocked(type);
            if (!refuse && type == SearchType::Search && allie::containsBlockedWord(object->m_searchQuery)) {
                refuse = true;
            }
            if (refuse) {
                Notification::create("Blocked by Parental Controls Plus", NotificationIcon::Error)->show();
                if (m_levelManagerDelegate) {
                    m_levelManagerDelegate->loadLevelsFailed(object->getKey());
                    m_levelManagerDelegate->loadLevelsFailed(object->getKey(), static_cast<int>(type));
                }
                return;
            }
            if (allie::blocked("ratedonly") && !allie::isLocalType(type)) {
                object->m_starFilter = true;
            }
        }
        GameLevelManager::getOnlineLevels(object);
    }

    void getLevelLists(GJSearchObject* object) {
        if (allie::blocked("lists")) {
            Notification::create("Blocked by Parental Controls Plus", NotificationIcon::Error)->show();
            return;
        }
        GameLevelManager::getLevelLists(object);
    }

    void getUsers(GJSearchObject* object) {
        if (object && object->m_searchType == SearchType::Users) {
            if (allie::blocked("usersearch") || allie::containsBlockedWord(object->m_searchQuery)) {
                Notification::create("Blocked by Parental Controls Plus", NotificationIcon::Error)->show();
                return;
            }
        }
        GameLevelManager::getUsers(object);
    }

    void uploadComment(std::string content, CommentType type, int levelID, int percent) {
        if (allie::blocked("comments")) {
            allie::deny("Posting comments");
            return;
        }
        if (allie::containsBlockedWord(content)) {
            allie::deny("A comment with a blocked word");
            return;
        }
        GameLevelManager::uploadComment(std::move(content), type, levelID, percent);
    }

    bool uploadFriendRequest(int accountID, std::string content) {
        if (allie::blocked("friendreq")) {
            allie::deny("Friend requests");
            return false;
        }
        return GameLevelManager::uploadFriendRequest(accountID, std::move(content));
    }

    void uploadLevel(GJGameLevel* level) {
        if (allie::blocked("upload")) {
            allie::deny("Uploading levels");
            return;
        }
        GameLevelManager::uploadLevel(level);
    }

    void uploadLevelList(GJLevelList* list) {
        if (allie::blocked("upload")) {
            allie::deny("Uploading lists");
            return;
        }
        GameLevelManager::uploadLevelList(list);
    }
};

// ------------------------------------------------------------------
// Social screens: block the buttons too, so nothing even opens
// ------------------------------------------------------------------
class $modify(AllieProfile, ProfilePage) {
    void onComment(CCObject* sender) {
        if (allie::blocked("comments")) return allie::deny("Posting comments");
        ProfilePage::onComment(sender);
    }

    void onSendMessage(CCObject* sender) {
        if (allie::blocked("messages")) return allie::deny("Private messages");
        ProfilePage::onSendMessage(sender);
    }

    void onMessages(CCObject* sender) {
        if (allie::blocked("messages")) return allie::deny("Private messages");
        ProfilePage::onMessages(sender);
    }

    void onFriend(CCObject* sender) {
        if (allie::blocked("friendreq")) return allie::deny("Friend requests");
        ProfilePage::onFriend(sender);
    }

    void onRequests(CCObject* sender) {
        if (allie::blocked("friendreq")) return allie::deny("Friend requests");
        ProfilePage::onRequests(sender);
    }
};

class $modify(AllieInfo, InfoLayer) {
    void onComment(CCObject* sender) {
        if (allie::blocked("comments")) return allie::deny("Posting comments");
        InfoLayer::onComment(sender);
    }
};

class $modify(AllieEditLevel, EditLevelLayer) {
    void onShare(CCObject* sender) {
        if (allie::blocked("upload")) return allie::deny("Uploading levels");
        EditLevelLayer::onShare(sender);
    }
};

// ------------------------------------------------------------------
// Daily play timer
// ------------------------------------------------------------------
namespace {
    bool s_timeUpShowing = false;

    void showTimeUp(Ref<PlayLayer> layer) {
        createQuickPopup(
            "Time's up!",
            "Today's play time limit has been reached.\nA parent can enter the PIN to add 15 more minutes.",
            "Quit level", "Parent PIN",
            [layer](FLAlertLayer*, bool pin) {
                if (!pin) {
                    s_timeUpShowing = false;
                    layer->onQuit();
                    return;
                }
                allie::requirePin(
                    [] {
                        allie::addExtraMinutes(15);
                        s_timeUpShowing = false;
                    },
                    [layer] { showTimeUp(layer); }
                );
            }
        );
    }
}

class $modify(AllieTimer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (allie::limitMinutes() <= 0) return;
        if (s_timeUpShowing) return;

        allie::addUsed(dt);
        if (allie::timeIsUp()) {
            s_timeUpShowing = true;
            this->pauseGame(false);
            showTimeUp(Ref<PlayLayer>(static_cast<PlayLayer*>(this)));
        }
    }
};
