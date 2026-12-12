#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Toggler.hpp>

class ControlPanel : public geode::Popup {
public:
    static void open();

protected:
    bool initPanel();
    void rebuild();
    void addToggleRow(char const* key, char const* label, float x, float y);
    void addTab(char const* text, int index, float x);
    void buildSearchPage();
    void buildSocialPage();
    void buildContentPage();
    void buildTimePage();

    cocos2d::CCNode* m_content = nullptr;
    int m_page = 0;
};
