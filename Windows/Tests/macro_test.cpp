#include <windows.h>
#include <cassert>
#include <iostream>
#include <string>
#include <map>
#include "../App/Macro.h"
#include "Engine.h"

// Settings the engine reads (see Engine.h); the app defines them in Core.cpp
int vLanguage = 1, vSwitchKeyStatus = 0, vCheckSpelling = 1, vUseModernOrthography = 1, vRestoreIfWrongSpelling = 1,
    vFixRecommendBrowser = 0, vUseSmartSwitchKey = 1, vOtherLanguage = 1, vAutoSwitchByTyping = 0;

// Simple test assertions
#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << std::endl; \
        return 1; \
    } \
} while(0)

// Types keys through the engine and gõ tắt the way Core.cpp's keyboard hook does, into a pretend screen.
// '<' is Backspace, '\n' Enter.
struct Sim {
    vKeyHookState* h = (vKeyHookState*)vKeyInit();
    std::wstring screen;
    int expansions = 0;

    struct Key { WORD vk; Uint16 key; bool shift; };
    static Key info(char c) {
        static const Uint16 L[26] = {KEY_A,KEY_B,KEY_C,KEY_D,KEY_E,KEY_F,KEY_G,KEY_H,KEY_I,KEY_J,KEY_K,KEY_L,KEY_M,
                                     KEY_N,KEY_O,KEY_P,KEY_Q,KEY_R,KEY_S,KEY_T,KEY_U,KEY_V,KEY_W,KEY_X,KEY_Y,KEY_Z};
        if (c >= 'a' && c <= 'z') return {(WORD)('A' + c - 'a'), L[c - 'a'], false};
        if (c >= 'A' && c <= 'Z') return {(WORD)c, L[c - 'A'], true};
        static const Uint16 D[10] = {KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9};
        if (c >= '0' && c <= '9') return {(WORD)c, D[c - '0'], false};
        switch (c) {
            case ' ': return {VK_SPACE, KEY_SPACE, false};
            case '\n': return {VK_RETURN, KEY_RETURN, false};
            case '<': return {VK_BACK, KEY_DELETE, false};
            case '.': return {VK_OEM_PERIOD, KEY_DOT, false};
            case ',': return {VK_OEM_COMMA, KEY_COMMA, false};
            case '/': return {VK_OEM_2, KEY_SLASH, false};
            case '?': return {VK_OEM_2, KEY_SLASH, true};
            case ';': return {VK_OEM_1, KEY_SEMICOLON, false};
            case ':': return {VK_OEM_1, KEY_SEMICOLON, true};
            case '\'': return {VK_OEM_7, KEY_QUOTE, false};
            case '!': return {'1', KEY_1, true};
            case '-': return {VK_OEM_MINUS, KEY_MINUS, false};
            case '=': return {VK_OEM_PLUS, KEY_EQUALS, false};
            case '+': return {VK_OEM_PLUS, KEY_EQUALS, true};
        }
        return {0, 0, false};
    }
    bool screenWord(std::wstring& w, int& keys) {
        Uint16 buf[MAX_BUFF];
        int n = vKeyGetCurrentWordScreen(buf, MAX_BUFF, &keys);
        if (n < 0) return false;
        w.assign(buf, buf + n);
        return true;
    }
    static wchar_t charOf(Uint32 d) { return (d & CHAR_CODE_MASK) ? (wchar_t)(d & 0xFFFF) : (wchar_t)keyCodeToCharacter(d); }
    void put(const Key& k) {
        if (k.key == KEY_DELETE) { if (!screen.empty()) screen.pop_back(); return; }
        if (k.key == KEY_RETURN) { screen += L'\n'; return; }
        screen += (wchar_t)keyCodeToCharacter(k.key | (k.shift ? CAPS_MASK : 0));
    }
    void press(char c) {
        Key k = info(c);
        bool joined = false;
        if (k.key == KEY_DELETE) {
            hkey::macro::onBackspace();
        } else if (hkey::macro::isDelimiter(k.vk, k.key, k.shift)) {
            std::wstring w; int keys = 0;
            bool have = vLanguage != 0 && screenWord(w, keys);
            const std::wstring* sw = have ? &w : nullptr;
            wchar_t dc = (wchar_t)keyCodeToCharacter(k.key | (k.shift ? CAPS_MASK : 0));
            hkey::macro::Match m;
            if (vLanguage != 0 && !have) {
                hkey::macro::reset();
            } else if (dc && hkey::macro::continuesShortcut(dc, sw)) {
                hkey::macro::commitWord(dc, sw);
                joined = true;
            } else if (hkey::macro::matchTyped(m, sw, keys, vLanguage != 0)) {
                if ((size_t)m.removeCount > screen.size()) { screen = L"<removed too much>"; return; }
                screen.erase(screen.size() - m.removeCount);
                screen += m.text;
                put(k);
                startNewSession();
                hkey::macro::reset();
                expansions++;
                return;
            } else {
                hkey::macro::reset();
            }
        } else {
            wchar_t ch = (wchar_t)keyCodeToCharacter(k.key | (k.shift ? CAPS_MASK : 0));
            bool engineBreak = k.key == KEY_MINUS || k.key == KEY_EQUALS || (k.shift && IS_NUMBER_KEY(k.key));
            std::wstring w; int keys = 0;
            if (ch && vLanguage != 0 && (engineBreak || IS_NUMBER_KEY(k.key)) && screenWord(w, keys) && (engineBreak || w.empty())) {
                hkey::macro::commitWord(ch, &w);
                joined = true;
            } else if (ch) {
                hkey::macro::onChar(ch, false);
            }
        }
        if (vLanguage == 0) { put(k); return; }
        vKeyHandleEvent(vKeyEvent::Keyboard, vKeyEventState::KeyDown, k.key, k.shift ? 1 : 0, false);
        if (k.key == KEY_DELETE && vKeyCurrentWordLength() == 0) hkey::macro::reset();
        if (h->code == vDoNothing) { put(k); return; }
        if (joined) {
            if (h->code == vRestore || h->code == vRestoreAndStartNewSession) hkey::macro::onWordRestored(); else hkey::macro::reset();
        }
        for (int i = 0; i < h->backspaceCount && !screen.empty(); i++) screen.pop_back();
        for (int i = h->newCharCount - 1; i >= 0; i--) screen += charOf(h->charData[i]);
        if (h->code == vRestore || h->code == vRestoreAndStartNewSession) put(k);
        if (h->code == vRestoreAndStartNewSession) startNewSession();
    }
    std::wstring type(const char* keys) {
        screen.clear(); expansions = 0;
        startNewSession(); hkey::macro::reset();
        for (const char* p = keys; *p; p++) press(*p);
        return screen;
    }
};

static int checkTyped(Sim& sim, const char* keys, const std::wstring& want, int line) {
    std::wstring got = sim.type(keys);
    if (got == want) return 0;
    std::cerr << "FAILED: typing \"" << keys << "\" at line " << line << " gave " << got.size() << " chars:";
    for (wchar_t c : got) std::cerr << " U+" << std::hex << (unsigned)c << std::dec;
    std::cerr << std::endl;
    return 1;
}
#define TEST_TYPED(sim, keys, want) do { if (checkTyped(sim, keys, want, __LINE__)) return 1; } while (0)

int wmain() {
    std::cout << "Testing Vikey Macro subsystem..." << std::endl;

    // 1. Initialize
    hkey::macro::init();
    hkey::macro::setEnabled(true, false);
    std::map<std::wstring, std::wstring> fixture = {
        {L"k", L"không"},
        {L"dc", L"được"},
        {L"ng", L"người"},
        {L"vn", L"Việt Nam"},
        {L"vk", L"Vikey"}
    };
    hkey::macro::setTableForTesting(fixture);
    std::cout << "Loaded " << hkey::macro::count() << " macros." << std::endl;
    TEST_ASSERT(hkey::macro::count() > 0);

    // 2. Test lowercase lookup
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    std::wstring repl;
    int len = 0;
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");
    TEST_ASSERT(len == 1);

    // 3. Test Title Case lookup (Shift+k)
    hkey::macro::reset();
    hkey::macro::onChar(L'K', false);
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"Không");
    TEST_ASSERT(len == 1);

    // 3b. Test All-Caps single char (CapsLock on: K -> KHÔNG)
    hkey::macro::reset();
    hkey::macro::onChar(L'K', true);
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"KHÔNG");
    TEST_ASSERT(len == 1);

    // 4. Test Multi-char lowercase: "dc" -> "được"
    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"được");
    TEST_ASSERT(len == 2);

    // 5. Test Multi-char Title Case: "Dc" -> "Được"
    hkey::macro::reset();
    hkey::macro::onChar(L'D');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"Được");
    TEST_ASSERT(len == 2);

    // 6. Test Multi-char All Uppercase: "DC" -> "ĐƯỢC"
    hkey::macro::reset();
    hkey::macro::onChar(L'D');
    hkey::macro::onChar(L'C');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"ĐƯỢC");
    TEST_ASSERT(len == 2);

    // 7. Test Backspace handling
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    hkey::macro::onChar(L'a'); // typed "ka"
    hkey::macro::onBackspace(); // backspaced to "k"
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");

    // 8. Test Delimiters
    TEST_ASSERT(hkey::macro::isDelimiter(VK_SPACE, 49, false)); // Space
    TEST_ASSERT(hkey::macro::isDelimiter(VK_RETURN, 36, false)); // Enter
    TEST_ASSERT(hkey::macro::isDelimiter(VK_TAB, 48, false)); // Tab
    TEST_ASSERT(hkey::macro::isDelimiter(VK_OEM_COMMA, 43, false)); // ,
    TEST_ASSERT(hkey::macro::isDelimiter(VK_OEM_PERIOD, 47, false)); // .

    // 9. Test Non-matching word
    hkey::macro::reset();
    hkey::macro::onChar(L'x');
    hkey::macro::onChar(L'y');
    hkey::macro::onChar(L'z');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 10. Test long word buffer overflow (65 chars + 'k' should NOT trigger 'k:không')
    hkey::macro::reset();
    for (int i = 0; i < 65; i++) {
        hkey::macro::onChar(L'x');
    }
    hkey::macro::onChar(L'k');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 10b. Test buffer overflow when shortcut is at beginning (e.g. 'k' + 64 'x' chars)
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    for (int i = 0; i < 64; i++) {
        hkey::macro::onChar(L'x');
    }
    TEST_ASSERT(!hkey::macro::match(repl, len));

    // 11. Test reset clears overflow
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");

    // 12. Typing "đc" (direct or Telex "ddc") must NOT trigger ASCII macro "dc"
    hkey::macro::reset();
    hkey::macro::onChar(L'đ');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len));

    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len, true));

    // 13. Explicit Vietnamese shortcut "đc" matches via Telex "ddc" in VN mode only
    fixture[L"đc"] = L"đồng chí";
    hkey::macro::setTableForTesting(fixture);
    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(!hkey::macro::match(repl, len, false));
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"đồng chí");

    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"được");

    // 14. Unicode Title Case & All-Caps on Vietnamese shortcut: "Đc" -> "Đồng chí", "ĐC" -> "ĐỒNG CHÍ"
    hkey::macro::reset();
    hkey::macro::onChar(L'Đ');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"Đồng chí");

    hkey::macro::reset();
    hkey::macro::onChar(L'Đ');
    hkey::macro::onChar(L'C');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"ĐỒNG CHÍ");

    // 15. Internal capitalization preserved when lowercase trigger: "vn" -> "Việt Nam", "VN" -> "VIỆT NAM"
    hkey::macro::reset();
    hkey::macro::onChar(L'v');
    hkey::macro::onChar(L'n');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"Việt Nam");

    hkey::macro::reset();
    hkey::macro::onChar(L'V');
    hkey::macro::onChar(L'N');
    TEST_ASSERT(hkey::macro::match(repl, len, true));
    TEST_ASSERT(repl == L"VIỆT NAM");

    // 16. macro.txt: spaces around the replacement are not part of it ("k: không" gives "không")
    hkey::macro::setTableFromTextForTesting(L"k: không \r\n  dc ||  được\t\r\nvn:Việt Nam\\t\r\n# k: comment\r\n");
    TEST_ASSERT(hkey::macro::count() == 3);
    hkey::macro::reset();
    hkey::macro::onChar(L'k');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"không");
    hkey::macro::reset();
    hkey::macro::onChar(L'd');
    hkey::macro::onChar(L'c');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"được");
    hkey::macro::reset();
    hkey::macro::onChar(L'v');
    hkey::macro::onChar(L'n');
    TEST_ASSERT(hkey::macro::match(repl, len));
    TEST_ASSERT(repl == L"Việt Nam\t");   // an escaped tab is kept

    // 17. Punctuation inside a shortcut ("v.v", "ko?", "tp.hcm"), matched on what the engine shows (Telex)
    hkey::macro::setTableFromTextForTesting(
        L"k:không\nv.v:vân vân\nko?:không à\ntp:thành phố\ntp.hcm:Thành phố Hồ Chí Minh\n"
        L"kĩ:kĩ thuật\nươ:ươm\na-b:alpha beta\nc++:C plus plus\n5/5:năm trên năm\n");
    Sim sim;
    TEST_TYPED(sim, "v.v ", L"vân vân ");
    TEST_ASSERT(sim.expansions == 1);
    TEST_TYPED(sim, "V.v ", L"Vân vân ");
    TEST_TYPED(sim, "v.v.", L"vân vân.");
    TEST_TYPED(sim, "ko? ", L"không à ");
    TEST_TYPED(sim, "tp.hcm ", L"Thành phố Hồ Chí Minh ");
    TEST_TYPED(sim, "tp. ", L"thành phố. ");       // "tp." starts "tp.hcm" but ends at "tp": the '.' is typed again
    TEST_TYPED(sim, "tp.x ", L"tp.x ");
    TEST_TYPED(sim, "k.", L"không.");               // no shortcut goes on with "k.": the '.' ends "k" as before
    TEST_TYPED(sim, "k ", L"không ");
    TEST_TYPED(sim, "kix ", L"kĩ thuật ");          // screen "kĩ", not the keys "kix"
    TEST_TYPED(sim, "uow ", L"ươm ");               // screen "ươ"
    TEST_TYPED(sim, "a-b ", L"alpha beta ");        // the engine starts a new word at '-'
    TEST_TYPED(sim, "c++ ", L"C plus plus ");
    TEST_TYPED(sim, "5/5 ", L"năm trên năm ");
    TEST_TYPED(sim, "xv.v ", L"xv.v ");             // not a whole word
    TEST_TYPED(sim, "v.<v ", L"vv ");               // Backspace back into "v." starts over
    TEST_TYPED(sim, "v.vx ", L"v.vx ");
    TEST_TYPED(sim, "ks ", L"ks ");                 // "ks" stays as the engine shows it, no "k" match
    TEST_TYPED(sim, "v .v ", L"v .v ");             // the word before the space is not part of ".v"
    TEST_TYPED(sim, "k  ", L"không  ");
    TEST_TYPED(sim, "x5/5 ", L"x5/5 ");

    // 18. The same in English mode: the keys as typed
    vLanguage = 0;
    TEST_TYPED(sim, "v.v ", L"vân vân ");
    TEST_TYPED(sim, "tp. ", L"thành phố. ");
    TEST_TYPED(sim, "a-b ", L"alpha beta ");
    TEST_TYPED(sim, "kix ", L"kix ");
    vLanguage = 1;

    std::cout << "All Vikey Macro unit tests PASSED successfully!" << std::endl;
    return 0;
}
