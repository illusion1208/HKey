#pragma once
#include <deque>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace hkey {

// Learns words whose auto-correction the user repeatedly rejects (either via immediate
// Backspace undo or by manually retyping the original raw word shortly after correction).
// Hook-thread owned: no locks or registry I/O inside.
class AutoCorrectLearner {
public:
    static constexpr int kLearnThreshold = 2;
    static constexpr size_t kMaxIgnored = 500;
    static constexpr size_t kMaxPending = 128;

    static std::string normalizeWord(const char* raw) {
        if (!raw) return {};
        std::string out;
        for (size_t i = 0; raw[i] != '\0'; i++) {
            if (i >= 31) return {};
            unsigned char c = (unsigned char)raw[i];
            if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
            else if (c < 'a' || c > 'z') return {};
            out.push_back((char)c);
        }
        return out.size() >= 2 ? out : std::string{};
    }

    bool isIgnored(const char* raw) const {
        std::string w = normalizeWord(raw);
        if (w.empty()) return false;
        return _ignoredSet.find(w) != _ignoredSet.end();
    }

    // Returns true when internal state changed and should be persisted.
    bool recordRejection(const char* raw) {
        std::string w = normalizeWord(raw);
        if (w.empty() || _ignoredSet.find(w) != _ignoredSet.end()) return false;

        auto it = _pendingCounts.find(w);
        if (it == _pendingCounts.end()) {
            _pendingCounts[w] = 1;
            _pendingOrder.push_back(w);
            it = _pendingCounts.find(w);
        } else {
            it->second++;
        }

        if (it->second >= kLearnThreshold) {
            _pendingCounts.erase(it);
            addIgnored(w);
        } else {
            while (_pendingCounts.size() > kMaxPending && !_pendingOrder.empty()) {
                std::string old = _pendingOrder.front();
                _pendingOrder.pop_front();
                auto oit = _pendingCounts.find(old);
                if (oit != _pendingCounts.end()) _pendingCounts.erase(oit);
            }
        }
        return true;
    }

    std::wstring serializeIgnored() const {
        std::wstring out;
        for (size_t i = 0; i < _ignoredOrder.size(); i++) {
            if (i > 0) out.push_back(L';');
            for (char c : _ignoredOrder[i]) out.push_back((wchar_t)c);
        }
        return out;
    }

    void loadIgnored(const std::wstring& data) {
        size_t pos = 0;
        while (pos < data.size()) {
            size_t end = data.find(L';', pos);
            if (end == std::wstring::npos) end = data.size();
            std::string tok;
            bool ascii = true;
            for (size_t i = pos; i < end; i++) {
                if (data[i] > 0x7F) { ascii = false; break; }
                tok.push_back((char)data[i]);
            }
            if (ascii) {
                std::string w = normalizeWord(tok.c_str());
                if (!w.empty()) addIgnored(w);
            }
            pos = end + 1;
        }
    }

    std::wstring serializePending() const {
        std::wstring out;
        for (const std::string& w : _pendingOrder) {
            auto it = _pendingCounts.find(w);
            if (it == _pendingCounts.end()) continue;
            if (it->second <= 0 || it->second >= kLearnThreshold) continue;
            if (_ignoredSet.find(w) != _ignoredSet.end()) continue;
            if (!out.empty()) out.push_back(L';');
            for (char c : w) out.push_back((wchar_t)c);
            out.push_back(L':');
            out += std::to_wstring(it->second);
        }
        return out;
    }

    void loadPending(const std::wstring& data) {
        size_t pos = 0;
        while (pos < data.size()) {
            size_t end = data.find(L';', pos);
            if (end == std::wstring::npos) end = data.size();
            std::string tok;
            bool ascii = true;
            for (size_t i = pos; i < end; i++) {
                if (data[i] > 0x7F) { ascii = false; break; }
                tok.push_back((char)data[i]);
            }
            if (ascii) {
                size_t colon = tok.find(':');
                if (colon != std::string::npos && colon > 0 && colon + 1 < tok.size()) {
                    std::string wordPart = tok.substr(0, colon);
                    std::string countPart = tok.substr(colon + 1);
                    std::string w = normalizeWord(wordPart.c_str());
                    int count = 0;
                    bool validCount = true;
                    for (char ch : countPart) {
                        if (ch < '0' || ch > '9') { validCount = false; break; }
                        count = count * 10 + (ch - '0');
                        if (count >= kLearnThreshold) { count = kLearnThreshold; break; }
                    }
                    if (!w.empty() && validCount && count >= 1 && _ignoredSet.find(w) == _ignoredSet.end()) {
                        if (count >= kLearnThreshold) {
                            _pendingCounts.erase(w);
                            addIgnored(w);
                        } else if (_pendingCounts.find(w) == _pendingCounts.end()) {
                            _pendingCounts[w] = count;
                            _pendingOrder.push_back(w);
                        }
                    }
                }
            }
            pos = end + 1;
        }
        while (_pendingCounts.size() > kMaxPending && !_pendingOrder.empty()) {
            std::string old = _pendingOrder.front();
            _pendingOrder.pop_front();
            auto oit = _pendingCounts.find(old);
            if (oit != _pendingCounts.end()) _pendingCounts.erase(oit);
        }
    }

    void clear() {
        _ignoredSet.clear();
        _ignoredOrder.clear();
        _pendingCounts.clear();
        _pendingOrder.clear();
    }

private:
    void addIgnored(const std::string& w) {
        if (_ignoredSet.find(w) != _ignoredSet.end()) return;
        _ignoredSet.insert(w);
        _ignoredOrder.push_back(w);
        while (_ignoredOrder.size() > kMaxIgnored) {
            _ignoredSet.erase(_ignoredOrder.front());
            _ignoredOrder.pop_front();
        }
    }

    std::unordered_set<std::string> _ignoredSet;
    std::deque<std::string> _ignoredOrder;
    std::unordered_map<std::string, int> _pendingCounts;
    std::deque<std::string> _pendingOrder;
};

} // namespace hkey
