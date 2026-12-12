#include "Config.hpp"
#include "PinPopup.hpp"
#include <Geode/utils/crypto.hpp>
#include <ctime>
#include <chrono>

using namespace geode::prelude;

namespace allie {

namespace {
    std::string blockKey(std::string_view key) {
        return std::string("block.") + std::string(key);
    }

    int s_failures = 0;
    std::chrono::steady_clock::time_point s_lockUntil{};

    // play timer state (loaded lazily from saved values)
    bool s_timeLoaded = false;
    double s_used = 0.0;
    int s_extraMinutes = 0;
    int s_day = -1;
    double s_sinceFlush = 0.0;

    int todayNumber() {
        std::time_t t = std::time(nullptr);
        std::tm* lt = std::localtime(&t);
        if (!lt) return 0;
        return lt->tm_year * 400 + lt->tm_yday;
    }

    void loadTime() {
        auto mod = Mod::get();
        int today = todayNumber();
        if (!s_timeLoaded) {
            s_timeLoaded = true;
            s_day = mod->getSavedValue<int>("time.day");
            s_used = mod->getSavedValue<double>("time.used");
            s_extraMinutes = mod->getSavedValue<int>("time.extra");
        }
        if (s_day != today) {
            s_day = today;
            s_used = 0.0;
            s_extraMinutes = 0;
            flushTime();
        }
    }

    std::string hashPin(std::string const& pin) {
        return geode::sha256(std::string("allie-control-v1:") + pin).toString();
    }

    std::string trim(std::string s) {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\n' || s.front() == '\r')) s.erase(s.begin());
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\n' || s.back() == '\r')) s.pop_back();
        return s;
    }

    std::vector<std::string> parseWords() {
        std::vector<std::string> out;
        std::string raw = wordsRaw();
        std::string cur;
        for (char c : raw) {
            if (c == ',' || c == '\n') {
                auto w = trim(cur);
                if (!w.empty()) out.push_back(geode::utils::string::toLower(w));
                cur.clear();
            } else {
                cur.push_back(c);
            }
        }
        auto w = trim(cur);
        if (!w.empty()) out.push_back(geode::utils::string::toLower(w));
        return out;
    }
}

// ---------------- blocking flags ----------------

bool blocked(std::string_view key) {
    return Mod::get()->getSavedValue<bool>(blockKey(key));
}

void setBlocked(std::string_view key, bool value) {
    Mod::get()->setSavedValue<bool>(blockKey(key), value);
}

char const* keyFor(SearchType type) {
    switch (type) {
        case SearchType::Recent: return "recent";
        case SearchType::Trending: return "trending";
        case SearchType::Downloaded: return "mostdownloaded";
        case SearchType::MostLiked: return "mostliked";
        case SearchType::Magic: return "magic";
        case SearchType::Awarded: return "awarded";
        case SearchType::StarAward: return "awarded";
        case SearchType::Sends: return "sent";
        case SearchType::Sent: return "sent";
        case SearchType::Featured: return "featured";
        case SearchType::FeaturedLite: return "featured";
        case SearchType::FeaturedGDW: return "featured";
        case SearchType::HallOfFame: return "halloffame";
        case SearchType::Followed: return "followed";
        case SearchType::Friends: return "friends";
        case SearchType::Hyped: return "hyped";
        case SearchType::Search: return "textsearch";
        case SearchType::Users: return "usersearch";
        default: return nullptr;
    }
}

bool searchTypeBlocked(SearchType type) {
    auto key = keyFor(type);
    return key && blocked(key);
}

bool isLocalType(SearchType type) {
    return static_cast<int>(type) >= 98;
}

// ---------------- PIN ----------------

bool hasPin() {
    return !Mod::get()->getSavedValue<std::string>("pin.hash").empty();
}

bool checkPin(std::string const& pin) {
    return hashPin(pin) == Mod::get()->getSavedValue<std::string>("pin.hash");
}

void setPin(std::string const& pin) {
    Mod::get()->setSavedValue<std::string>("pin.hash", hashPin(pin));
}

int lockoutSecondsLeft() {
    auto now = std::chrono::steady_clock::now();
    if (now >= s_lockUntil) return 0;
    return static_cast<int>(std::chrono::duration_cast<std::chrono::seconds>(s_lockUntil - now).count()) + 1;
}

void registerPinFailure() {
    s_failures++;
    if (s_failures >= 5) {
        s_failures = 0;
        s_lockUntil = std::chrono::steady_clock::now() + std::chrono::seconds(60);
    }
}

void registerPinSuccess() {
    s_failures = 0;
}

// ---------------- word filter ----------------

std::string wordsRaw() {
    return Mod::get()->getSavedValue<std::string>("words.raw");
}

void setWordsRaw(std::string const& raw) {
    Mod::get()->setSavedValue<std::string>("words.raw", raw);
}

bool hasWords() {
    return !parseWords().empty();
}

bool containsBlockedWord(std::string_view text) {
    auto words = parseWords();
    if (words.empty()) return false;
    auto lower = geode::utils::string::toLower(std::string(text));
    for (auto const& w : words) {
        if (lower.find(w) != std::string::npos) return true;
    }
    return false;
}

// ---------------- play timer ----------------

int limitMinutes() {
    return Mod::get()->getSavedValue<int>("time.limit");
}

void setLimitMinutes(int minutes) {
    if (minutes < 0) minutes = 0;
    Mod::get()->setSavedValue<int>("time.limit", minutes);
}

double usedSeconds() {
    loadTime();
    return s_used;
}

void addUsed(double seconds) {
    loadTime();
    s_used += seconds;
    s_sinceFlush += seconds;
    if (s_sinceFlush >= 5.0) flushTime();
}

void resetUsed() {
    loadTime();
    s_used = 0.0;
    s_extraMinutes = 0;
    flushTime();
}

void addExtraMinutes(int minutes) {
    loadTime();
    s_extraMinutes += minutes;
    flushTime();
}

bool timeIsUp() {
    int limit = limitMinutes();
    if (limit <= 0) return false;
    loadTime();
    return s_used >= (limit + s_extraMinutes) * 60.0;
}

void flushTime() {
    s_sinceFlush = 0.0;
    auto mod = Mod::get();
    mod->setSavedValue<int>("time.day", s_day);
    mod->setSavedValue<double>("time.used", s_used);
    mod->setSavedValue<int>("time.extra", s_extraMinutes);
}

// ---------------- helpers ----------------

void deny(std::string const& what) {
    createQuickPopup(
        "Parental Controls Plus",
        what + " is turned off by a parent.",
        "OK", nullptr, nullptr
    );
}

void requirePin(std::function<void()> onOk, std::function<void()> onFail) {
    if (!hasPin()) {
        if (onOk) onOk();
        return;
    }
    PinPopup::open(PinPopup::Mode::Verify, "Enter parent PIN", [onOk, onFail](bool ok) {
        if (ok) {
            if (onOk) onOk();
        } else if (onFail) {
            onFail();
        }
    });
}

}
