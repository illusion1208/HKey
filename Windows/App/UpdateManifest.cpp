// Signed update manifest (H7). See UpdateManifest.h for the format.
#include "UpdateManifest.h"
#include <cstdlib>
#include <cstring>
#include <sstream>

extern "C" {
#include "third_party/tweetnacl.h"
}

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <cstdio>
#endif

namespace {

bool systemRandom(unsigned char* buf, size_t n) {
#ifdef _WIN32
    return BCryptGenRandom(nullptr, buf, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
#else
    FILE* f = std::fopen("/dev/urandom", "rb");
    if (!f) return false;
    size_t got = std::fread(buf, 1, n, f);
    std::fclose(f);
    return got == n;
#endif
}

// TweetNaCl's crypto_sign_keypair draws its 32-byte seed through randombytes(); to derive the key pair of
// a given seed, publicKeyFromSeed/sign hand that seed to the next call.
thread_local const unsigned char* g_nextSeed = nullptr;

bool isHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int hexVal(char c) { return c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10; }

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b++;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) e--;
    return s.substr(b, e - b);
}

bool keypairFromSeed(const std::string& seedHex, unsigned char pk[32], unsigned char sk[64]) {
    std::vector<unsigned char> seed;
    if (!hkey::manifest::hexToBytes(trim(seedHex), seed) || seed.size() != 32) return false;
    g_nextSeed = seed.data();
    crypto_sign_keypair(pk, sk);
    bool used = g_nextSeed == nullptr;
    g_nextSeed = nullptr;
    std::memset(seed.data(), 0, seed.size());
    return used;
}

} // namespace

extern "C" void randombytes(unsigned char* buf, unsigned long long n) {
    if (g_nextSeed && n == 32) {
        std::memcpy(buf, g_nextSeed, 32);
        g_nextSeed = nullptr;
        return;
    }
    if (!systemRandom(buf, (size_t)n)) std::abort();  // never make a key from weak randomness
}

namespace hkey { namespace manifest {

bool hexToBytes(const std::string& hex, std::vector<unsigned char>& out) {
    out.clear();
    if (hex.size() % 2) return false;
    out.reserve(hex.size() / 2);
    for (size_t i = 0; i < hex.size(); i += 2) {
        if (!isHex(hex[i]) || !isHex(hex[i + 1])) { out.clear(); return false; }
        out.push_back((unsigned char)(hexVal(hex[i]) * 16 + hexVal(hex[i + 1])));
    }
    return true;
}

std::string bytesToHex(const unsigned char* data, size_t len) {
    static const char digits[] = "0123456789abcdef";
    std::string s;
    s.reserve(len * 2);
    for (size_t i = 0; i < len; i++) {
        s.push_back(digits[data[i] >> 4]);
        s.push_back(digits[data[i] & 15]);
    }
    return s;
}

bool parse(const std::string& text, Manifest& out, std::string& err) {
    out = Manifest();
    err.clear();
    std::istringstream in(text);
    std::string line;
    bool header = false, haveVersion = false;
    int lineNo = 0;
    while (std::getline(in, line)) {
        lineNo++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ls(line);
        std::string key;
        ls >> key;
        if (!header) {
            std::string format, extra;
            ls >> format >> extra;
            if (key != "hkey-update" || format != "1" || !extra.empty()) {
                err = "not an HKey update manifest (format 1)";
                return false;
            }
            header = true;
            continue;
        }
        if (key == "version") {
            std::string v, extra;
            ls >> v >> extra;
            if (haveVersion || v.empty() || !extra.empty()) {
                err = "bad or repeated version line " + std::to_string(lineNo);
                return false;
            }
            out.version = v;
            haveVersion = true;
        } else if (key == "file") {
            FileEntry f;
            std::string size, extra;
            ls >> f.name >> f.sha256 >> size >> extra;
            bool ok = !f.name.empty() && f.sha256.size() == 64 && !size.empty() && size.size() <= 19 && extra.empty();
            for (char& c : f.sha256) {
                if (!isHex(c)) ok = false;
                c = (char)(c | 0x20);
            }
            for (char c : size) if (c < '0' || c > '9') ok = false;
            if (ok) f.size = std::strtoull(size.c_str(), nullptr, 10);
            if (!ok || f.size == 0 || findFile(out, f.name)) {
                err = "bad or repeated file line " + std::to_string(lineNo);
                return false;
            }
            out.files.push_back(f);
        }
    }
    if (!header || !haveVersion || out.files.empty()) {
        err = !header ? "empty manifest" : !haveVersion ? "no version line" : "no file lines";
        return false;
    }
    return true;
}

const FileEntry* findFile(const Manifest& m, const std::string& name) {
    for (const FileEntry& f : m.files) {
        if (f.name == name) return &f;
    }
    return nullptr;
}

bool verify(const std::string& message, const std::string& sigHex, const std::string& publicKeyHex) {
    std::vector<unsigned char> sig, pk;
    if (!hexToBytes(trim(sigHex), sig) || sig.size() != crypto_sign_BYTES) return false;
    if (!hexToBytes(trim(publicKeyHex), pk) || pk.size() != crypto_sign_PUBLICKEYBYTES) return false;
    std::vector<unsigned char> sm(sig);
    sm.insert(sm.end(), message.begin(), message.end());
    std::vector<unsigned char> m(sm.size());
    unsigned long long mlen = 0;
    if (crypto_sign_open(m.data(), &mlen, sm.data(), sm.size(), pk.data()) != 0) return false;
    return mlen == message.size();
}

bool verifyAny(const std::string& message, const std::string& sigHex, const std::string& publicKeysList) {
    std::vector<std::string> keys;
    size_t i = 0, n = publicKeysList.size();
    while (i < n) {
        while (i < n && (publicKeysList[i] == ';' || publicKeysList[i] == ',' ||
                         publicKeysList[i] == ' ' || publicKeysList[i] == '\t' ||
                         publicKeysList[i] == '\r' || publicKeysList[i] == '\n')) i++;
        size_t start = i;
        while (i < n && publicKeysList[i] != ';' && publicKeysList[i] != ',' &&
               publicKeysList[i] != ' ' && publicKeysList[i] != '\t' &&
               publicKeysList[i] != '\r' && publicKeysList[i] != '\n') i++;
        if (i > start) {
            std::string tok = publicKeysList.substr(start, i - start);
            std::vector<unsigned char> pk;
            if (!hexToBytes(tok, pk) || pk.size() != crypto_sign_PUBLICKEYBYTES) return false;
            keys.push_back(std::move(tok));
        }
    }
    if (keys.empty()) return false;
    for (const std::string& k : keys) {
        if (verify(message, sigHex, k)) return true;
    }
    return false;
}

bool publicKeyFromSeed(const std::string& seedHex, std::string& publicKeyHexOut) {
    unsigned char pk[32], sk[64];
    if (!keypairFromSeed(seedHex, pk, sk)) return false;
    std::memset(sk, 0, sizeof(sk));
    publicKeyHexOut = bytesToHex(pk, sizeof(pk));
    return true;
}

bool sign(const std::string& message, const std::string& seedHex, std::string& sigHexOut) {
    unsigned char pk[32], sk[64];
    if (!keypairFromSeed(seedHex, pk, sk)) return false;
    std::vector<unsigned char> sm(message.size() + crypto_sign_BYTES);
    unsigned long long smlen = 0;
    crypto_sign(sm.data(), &smlen, (const unsigned char*)message.data(), message.size(), sk);
    std::memset(sk, 0, sizeof(sk));
    if (smlen != sm.size()) return false;
    sigHexOut = bytesToHex(sm.data(), crypto_sign_BYTES);
    return verify(message, sigHexOut, bytesToHex(pk, sizeof(pk)));
}

bool generateSeed(std::string& seedHexOut) {
    unsigned char seed[32];
    if (!systemRandom(seed, sizeof(seed))) return false;
    seedHexOut = bytesToHex(seed, sizeof(seed));
    std::memset(seed, 0, sizeof(seed));
    return true;
}

}} // namespace hkey::manifest
