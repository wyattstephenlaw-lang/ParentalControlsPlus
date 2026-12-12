#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>

class PinPopup : public geode::Popup {
public:
    enum class Mode { Verify, Set };

    static void open(Mode mode, std::string title, std::function<void(bool)> callback);

protected:
    bool initPin(Mode mode, std::string title, std::function<void(bool)> callback);
    void submit();
    void onClose(cocos2d::CCObject* sender) override;

    Mode m_mode = Mode::Verify;
    std::function<void(bool)> m_callback;
    geode::TextInput* m_first = nullptr;
    geode::TextInput* m_second = nullptr;
    bool m_finished = false;
};
