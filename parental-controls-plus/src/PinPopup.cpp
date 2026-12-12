#include "PinPopup.hpp"
#include "Config.hpp"
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

void PinPopup::open(Mode mode, std::string title, std::function<void(bool)> callback) {
    auto ret = new PinPopup();
    if (ret->initPin(mode, std::move(title), std::move(callback))) {
        ret->autorelease();
        ret->show();
        return;
    }
    delete ret;
}

bool PinPopup::initPin(Mode mode, std::string title, std::function<void(bool)> callback) {
    float height = mode == Mode::Set ? 200.f : 160.f;
    if (!Popup::init(280.f, height, "square01_001.png")) return false;

    m_mode = mode;
    m_callback = std::move(callback);
    this->setTitle(title);

    if (mode == Mode::Set) {
        auto hint = Label::create("Choose a PIN of 4 to 8 digits", "chatFont.fnt");
        hint->setScale(0.7f);
        m_mainLayer->addChildAtPosition(hint, Anchor::Center, {0.f, 40.f});

        m_first = TextInput::create(140.f, "New PIN", "bigFont.fnt");
        m_first->setPasswordMode(true);
        m_first->setCommonFilter(CommonFilter::Uint);
        m_first->setMaxCharCount(8);
        m_mainLayer->addChildAtPosition(m_first, Anchor::Center, {0.f, 12.f});

        m_second = TextInput::create(140.f, "Repeat PIN", "bigFont.fnt");
        m_second->setPasswordMode(true);
        m_second->setCommonFilter(CommonFilter::Uint);
        m_second->setMaxCharCount(8);
        m_mainLayer->addChildAtPosition(m_second, Anchor::Center, {0.f, -22.f});
    } else {
        m_first = TextInput::create(140.f, "PIN", "bigFont.fnt");
        m_first->setPasswordMode(true);
        m_first->setCommonFilter(CommonFilter::Uint);
        m_first->setMaxCharCount(8);
        m_first->setEnterCallback([this](std::string const&) { this->submit(); });
        m_mainLayer->addChildAtPosition(m_first, Anchor::Center, {0.f, 10.f});
    }

    auto okBtn = Button::createWithNode(
        ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", 0.8f),
        [this](Button*) { this->submit(); }
    );
    okBtn->setScaleMultiplier(1.125f);
    m_mainLayer->addChildAtPosition(okBtn, Anchor::Bottom, {0.f, 28.f});

    return true;
}

void PinPopup::submit() {
    if (m_finished) return;

    if (m_mode == Mode::Verify) {
        int wait = allie::lockoutSecondsLeft();
        if (wait > 0) {
            Notification::create(fmt::format("Too many tries. Wait {}s.", wait), NotificationIcon::Error)->show();
            return;
        }
        std::string pin = m_first->getString();
        if (allie::checkPin(pin)) {
            allie::registerPinSuccess();
            m_finished = true;
            auto cb = m_callback;
            Popup::onClose(nullptr);
            if (cb) cb(true);
        } else {
            allie::registerPinFailure();
            Notification::create("Wrong PIN", NotificationIcon::Error)->show();
            m_first->setString("");
        }
        return;
    }

    std::string a = m_first->getString();
    std::string b = m_second->getString();
    if (a.size() < 4) {
        Notification::create("PIN must be at least 4 digits", NotificationIcon::Warning)->show();
        return;
    }
    if (a != b) {
        Notification::create("PINs do not match", NotificationIcon::Error)->show();
        m_second->setString("");
        return;
    }
    allie::setPin(a);
    m_finished = true;
    auto cb = m_callback;
    Popup::onClose(nullptr);
    Notification::create("PIN saved", NotificationIcon::Success)->show();
    if (cb) cb(true);
}

void PinPopup::onClose(CCObject* sender) {
    if (!m_finished) {
        m_finished = true;
        auto cb = m_callback;
        Popup::onClose(sender);
        if (cb) cb(false);
        return;
    }
    Popup::onClose(sender);
}
