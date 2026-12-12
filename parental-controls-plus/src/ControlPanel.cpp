#include "ControlPanel.hpp"
#include "PinPopup.hpp"
#include "Config.hpp"
#include <Geode/binding/ParentalOptionsLayer.hpp>
#include <Geode/ui/Notification.hpp>

using namespace geode::prelude;

void ControlPanel::open() {
    auto ret = new ControlPanel();
    if (ret->initPanel()) {
        ret->autorelease();
        ret->show();
        return;
    }
    delete ret;
}

bool ControlPanel::initPanel() {
    if (!Popup::init(430.f, 310.f, "square01_001.png")) return false;
    this->setTitle("Parental Controls Plus");
    this->rebuild();
    return true;
}

void ControlPanel::rebuild() {
    if (m_content) {
        m_content->removeFromParent();
        m_content = nullptr;
    }
    m_content = CCNode::create();
    m_content->setContentSize(m_mainLayer->getContentSize());
    m_content->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_content);

    this->addTab("Search", 0, -141.f);
    this->addTab("Social", 1, -47.f);
    this->addTab("Content", 2, 47.f);
    this->addTab("Time", 3, 141.f);

    switch (m_page) {
        case 0: this->buildSearchPage(); break;
        case 1: this->buildSocialPage(); break;
        case 2: this->buildContentPage(); break;
        default: this->buildTimePage(); break;
    }

    // bottom buttons
    bool pinSet = allie::hasPin();
    auto pinBtn = Button::createWithNode(
        ButtonSprite::create(pinSet ? "Change PIN" : "Set PIN", 110, true, "goldFont.fnt", "GJ_button_01.png", 28.f, 0.7f),
        [this](Button*) {
            auto doSet = [this]() {
                PinPopup::open(PinPopup::Mode::Set, "New parent PIN", [this](bool) { this->rebuild(); });
            };
            if (allie::hasPin()) {
                PinPopup::open(PinPopup::Mode::Verify, "Current PIN", [doSet](bool ok) { if (ok) doSet(); });
            } else {
                doSet();
            }
        }
    );
    pinBtn->setScaleMultiplier(1.1f);
    m_content->addChildAtPosition(pinBtn, Anchor::Bottom, {-75.f, 26.f});

    auto vanillaBtn = Button::createWithNode(
        ButtonSprite::create("Vanilla Options", 130, true, "goldFont.fnt", "GJ_button_04.png", 28.f, 0.7f),
        [](Button*) {
            ParentalOptionsLayer::create()->show();
        }
    );
    vanillaBtn->setScaleMultiplier(1.1f);
    m_content->addChildAtPosition(vanillaBtn, Anchor::Bottom, {75.f, 26.f});

    if (!pinSet) {
        auto warn = Label::create("No PIN yet: anyone can open this panel!", "chatFont.fnt");
        warn->setScale(0.65f);
        warn->setColor({255, 120, 120});
        m_content->addChildAtPosition(warn, Anchor::Bottom, {0.f, 54.f});
    }
}

void ControlPanel::addTab(char const* text, int index, float x) {
    bool selected = index == m_page;
    auto btn = Button::createWithNode(
        ButtonSprite::create(text, 80, true, "goldFont.fnt", selected ? "GJ_button_02.png" : "GJ_button_04.png", 26.f, 0.65f),
        [this, index](Button*) {
            if (m_page == index) return;
            m_page = index;
            this->rebuild();
        }
    );
    btn->setScaleMultiplier(1.08f);
    m_content->addChildAtPosition(btn, Anchor::Top, {x, -44.f});
}

void ControlPanel::addToggleRow(char const* key, char const* label, float x, float y) {
    auto toggle = Toggler::createWithStandardSprites(
        [key](Toggler*, bool on) { allie::setBlocked(key, on); }
    );
    toggle->setScale(0.55f);
    toggle->setToggled(allie::blocked(key));
    m_content->addChildAtPosition(toggle, Anchor::Center, {x, y});

    auto text = Label::create(label, "bigFont.fnt");
    text->setScale(0.3f);
    m_content->addChildAtPosition(text, Anchor::Center, {x + 16.f, y}, {0.f, 0.5f});
}

void ControlPanel::buildSearchPage() {
    auto hint = Label::create("Switch ON to hide and block it", "chatFont.fnt");
    hint->setScale(0.65f);
    m_content->addChildAtPosition(hint, Anchor::Center, {0.f, 72.f});

    int count = static_cast<int>(std::size(allie::kSearchToggles));
    int perColumn = (count + 1) / 2;
    for (int i = 0; i < count; i++) {
        int col = i / perColumn;
        int row = i % perColumn;
        float x = col == 0 ? -185.f : 20.f;
        float y = 48.f - row * 21.f;
        this->addToggleRow(allie::kSearchToggles[i].key, allie::kSearchToggles[i].label, x, y);
    }
}

void ControlPanel::buildSocialPage() {
    auto hint = Label::create("Switch ON to block it", "chatFont.fnt");
    hint->setScale(0.65f);
    m_content->addChildAtPosition(hint, Anchor::Center, {0.f, 72.f});

    int count = static_cast<int>(std::size(allie::kSocialToggles));
    for (int i = 0; i < count; i++) {
        this->addToggleRow(allie::kSocialToggles[i].key, allie::kSocialToggles[i].label, -100.f, 42.f - i * 28.f);
    }
}

void ControlPanel::buildContentPage() {
    this->addToggleRow("ratedonly", "Show rated levels only", -150.f, 62.f);

    auto label = Label::create("Blocked words (separate with commas)", "chatFont.fnt");
    label->setScale(0.7f);
    m_content->addChildAtPosition(label, Anchor::Center, {0.f, 28.f});

    auto input = TextInput::create(360.f, "word1, word2, word3", "chatFont.fnt");
    input->setCommonFilter(CommonFilter::None);
    input->setMaxCharCount(300);
    input->setString(allie::wordsRaw());
    input->setCallback([](std::string const& value) { allie::setWordsRaw(value); });
    m_content->addChildAtPosition(input, Anchor::Center, {0.f, 2.f});

    auto note = Label::create(
        "Levels whose name, creator or description contain a blocked word\nare hidden, and searches containing one are refused.",
        "chatFont.fnt"
    );
    note->setScale(0.6f);
    note->setAlignment(Label::Alignment::Center);
    m_content->addChildAtPosition(note, Anchor::Center, {0.f, -38.f});
}

void ControlPanel::buildTimePage() {
    auto label = Label::create("Daily play limit in minutes (0 = no limit)", "chatFont.fnt");
    label->setScale(0.7f);
    m_content->addChildAtPosition(label, Anchor::Center, {0.f, 62.f});

    auto input = TextInput::create(100.f, "0", "bigFont.fnt");
    input->setCommonFilter(CommonFilter::Uint);
    input->setMaxCharCount(4);
    input->setString(std::to_string(allie::limitMinutes()));
    input->setCallback([](std::string const& value) {
        int minutes = 0;
        try { minutes = value.empty() ? 0 : std::stoi(value); } catch (...) { minutes = 0; }
        allie::setLimitMinutes(minutes);
    });
    m_content->addChildAtPosition(input, Anchor::Center, {0.f, 34.f});

    int usedMin = static_cast<int>(allie::usedSeconds() / 60.0);
    auto used = Label::create(fmt::format("Played today: {} min", usedMin), "chatFont.fnt");
    used->setScale(0.75f);
    m_content->addChildAtPosition(used, Anchor::Center, {0.f, 4.f});

    auto resetBtn = Button::createWithNode(
        ButtonSprite::create("Reset today", 110, true, "goldFont.fnt", "GJ_button_04.png", 26.f, 0.65f),
        [this](Button*) {
            allie::resetUsed();
            Notification::create("Today's timer was reset", NotificationIcon::Success)->show();
            this->rebuild();
        }
    );
    resetBtn->setScaleMultiplier(1.1f);
    m_content->addChildAtPosition(resetBtn, Anchor::Center, {0.f, -26.f});

    auto note = Label::create(
        "The timer counts time spent inside levels. When it runs out, a PIN\nis needed to add 15 more minutes. Set a PIN first.",
        "chatFont.fnt"
    );
    note->setScale(0.6f);
    note->setAlignment(Label::Alignment::Center);
    m_content->addChildAtPosition(note, Anchor::Center, {0.f, -58.f});
}
