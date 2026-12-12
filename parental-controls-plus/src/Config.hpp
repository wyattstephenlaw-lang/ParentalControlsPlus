#pragma once
#include <Geode/Geode.hpp>
#include <functional>
#include <string>
#include <string_view>

namespace allie {

struct ToggleDef {
    char const* key;
    char const* label;
};

// Every toggle means "Block this". ON = blocked.
inline constexpr ToggleDef kSearchToggles[] = {
    {"recent", "Recent tab"},
    {"trending", "Trending tab"},
    {"mostdownloaded", "Most Downloaded tab"},
    {"mostliked", "Most Liked tab"},
    {"magic", "Magic tab"},
    {"awarded", "Awarded tab"},
    {"sent", "Sent tab"},
    {"featured", "Featured tab"},
    {"halloffame", "Hall of Fame"},
    {"followed", "Followed tab"},
    {"friends", "Friends tab"},
    {"hyped", "Hyped tab"},
    {"textsearch", "Name / ID search"},
    {"usersearch", "User search"},
    {"lists", "Level lists"},
};

inline constexpr ToggleDef kSocialToggles[] = {
    {"comments", "Posting comments"},
    {"messages", "Private messages"},
    {"friendreq", "Friend requests"},
    {"upload", "Uploading levels and lists"},
};

// ---- blocking flags ----
bool blocked(std::string_view key);
void setBlocked(std::string_view key, bool value);
char const* keyFor(SearchType type);
bool searchTypeBlocked(SearchType type);
bool isLocalType(SearchType type);

// ---- PIN ----
bool hasPin();
bool checkPin(std::string const& pin);
void setPin(std::string const& pin);
// wrong-guess lockout: returns seconds left (0 = not locked)
int lockoutSecondsLeft();
void registerPinFailure();
void registerPinSuccess();

// ---- word filter ----
std::string wordsRaw();
void setWordsRaw(std::string const& raw);
bool hasWords();
bool containsBlockedWord(std::string_view text);

// ---- play timer ----
int limitMinutes();
void setLimitMinutes(int minutes);
double usedSeconds();
void addUsed(double seconds);
void resetUsed();
void addExtraMinutes(int minutes);
bool timeIsUp();
void flushTime();

// ---- helpers ----
void deny(std::string const& what);
// Runs onOk right away if no PIN is set, otherwise asks for the PIN first.
void requirePin(std::function<void()> onOk, std::function<void()> onFail = nullptr);

}
