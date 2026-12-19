#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <map>

namespace hkey { namespace macro {

// Initialize macro system (loads macro.txt from portable dir or %APPDATA%\HKey\macro.txt)
void init();

// Reload macro table from disk (called automatically if file timestamp changes)
void reload();
void reloadIfModified();

// Check if macro expansion is enabled
bool isEnabled();
void setEnabled(bool enabled, bool persist = true);

// Get the resolved path to macro.txt
std::wstring macroFilePath();

// Open macro.txt in default text editor (notepad)
void openMacroFile();

// Keystroke tracking: feeds keys to the macro buffer
void onChar(wchar_t c, bool capsLock = false);
void onBackspace();
void reset();

// Check if a character is a macro delimiter (Space, Enter, Tab, punctuation...)
bool isDelimiter(WORD vk, unsigned short engineKey, bool shift);

// Soft delimiters (. , / ' ; : ! ?) end a word but may also be part of a shortcut ("v.v", "ko?", "5/5").
bool isSoftDelimiterChar(wchar_t c);
// True when the soft delimiter `c` typed next still spells the start of some shortcut: it then joins the shortcut
// (commitWord) instead of ending it. `screenWord`: as for matchTyped.
bool continuesShortcut(wchar_t c, const std::wstring* screenWord);
// `c` ends the engine's word but stays in the shortcut: a soft delimiter that continuesShortcut, or in Vietnamese
// mode a key the engine breaks words on that is no delimiter here ("a-b", "c++"). The word's screen text is kept.
void commitWord(wchar_t c, const std::wstring* screenWord);
// Right after commitWord: the engine put the word before it back to its keys (spelling restore)
void onWordRestored();

struct Match {
    std::wstring text;    // replacement (case matched), plus any soft delimiters typed after the shortcut
    int removeCount = 0;  // characters on screen now for what was typed
};
// Looks the typed shortcut up as the screen shows it, then as typed (and with Telex doubles collapsed when
// allowTelexCollapse). `screenWord` is the engine's word being typed, as on screen (Vietnamese mode: "uow" is
// "ươ", tone keys count), with `screenWordKeys` the keys it holds; nullptr when the screen shows the keys as typed
// (English mode). Soft delimiters that no shortcut has ("k." with only "k") are typed again after the replacement.
bool matchTyped(Match& out, const std::wstring* screenWord, int screenWordKeys, bool allowTelexCollapse);
// The same with the screen showing the keys as typed; outShortcutLen = characters to remove
bool match(std::wstring& outReplacement, int& outShortcutLen, bool allowTelexCollapse = true);

// Number of loaded macros
size_t count();

// Testing helper to isolate and fixture macro table in RAM
void setTableForTesting(const std::map<std::wstring, std::wstring>& table);
void setTableFromTextForTesting(const std::wstring& macroFileText);   // parsed as macro.txt is

}} // namespace hkey::macro
