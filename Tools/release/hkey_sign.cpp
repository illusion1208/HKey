// hkey_sign: Ed25519 keys and signatures for HKey's signed update manifest (H7, Windows/App/UpdateManifest.h).
//
//   hkey_sign keygen <secret-key-file> <public-key-file>   new key pair; refuses to overwrite either file
//   hkey_sign pubkey <secret-key>                          prints the public key of a secret key
//   hkey_sign sign <secret-key> <update.txt>               checks update.txt, writes update.txt.sig
//   hkey_sign verify <public-key> <update.txt> [sig-file]  exit 0 only for a valid signature
//
// <secret-key> is a file holding the 64-hex seed, or env:NAME to read it from an environment variable (CI).
// <public-key> is a file such as Windows/App/update_pubkey.txt, or the 64 hex characters themselves.
// Keep the secret key outside the repository; commit only the public key.
#include "UpdateManifest.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

using namespace hkey::manifest;

static bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

static bool fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return (bool)f;
}

static bool writeNewFile(const std::string& path, const std::string& text) {
    if (fileExists(path)) {
        std::fprintf(stderr, "refusing to overwrite %s\n", path.c_str());
        return false;
    }
    std::ofstream f(path, std::ios::binary);
    f << text;
    f.close();
    return (bool)f;
}

static std::string trimmed(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
    size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t')) b++;
    return s.substr(b);
}

static bool loadSecret(const std::string& spec, std::string& seed) {
    if (spec.rfind("env:", 0) == 0) {
        const char* v = std::getenv(spec.c_str() + 4);
        if (!v || !*v) { std::fprintf(stderr, "environment variable %s is empty\n", spec.c_str() + 4); return false; }
        seed = trimmed(v);
    } else if (!readFile(spec, seed)) {
        std::fprintf(stderr, "cannot read %s\n", spec.c_str());
        return false;
    }
    seed = trimmed(seed);
    std::string pk;
    if (!publicKeyFromSeed(seed, pk)) { std::fprintf(stderr, "the secret key must be 64 hex characters\n"); return false; }
    return true;
}

static bool loadPublicKeys(const std::string& spec, std::string& pksOut) {
    std::vector<unsigned char> bytes;
    if (hexToBytes(spec, bytes) && bytes.size() == 32) { pksOut = spec; return true; }
    std::string raw;
    if (!readFile(spec, raw)) { std::fprintf(stderr, "cannot read %s\n", spec.c_str()); return false; }
    std::istringstream in(raw);
    std::string line, joined;
    while (std::getline(in, line)) {
        line = trimmed(line);
        if (line.empty() || line[0] == '#') continue;
        if (!hexToBytes(line, bytes) || bytes.size() != 32) {
            std::fprintf(stderr, "each public key must be 64 hex characters\n");
            return false;
        }
        if (!joined.empty()) joined += ';';
        joined += line;
    }
    if (joined.empty()) { std::fprintf(stderr, "no public key found in %s\n", spec.c_str()); return false; }
    pksOut = joined;
    return true;
}

static int usage() {
    std::fprintf(stderr,
        "usage:\n"
        "  hkey_sign keygen <secret-key-file> <public-key-file>\n"
        "  hkey_sign pubkey <secret-key-file|env:NAME>\n"
        "  hkey_sign sign <secret-key-file|env:NAME> <update.txt>\n"
        "  hkey_sign verify <public-key-file|hex> <update.txt> [sig-file]\n");
    return 2;
}

int main(int argc, char** argv) {
    if (argc < 2) return usage();
    std::string cmd = argv[1];
    if (cmd == "keygen" && argc == 4) {
        std::string seed, pk;
        if (!generateSeed(seed) || !publicKeyFromSeed(seed, pk)) { std::fprintf(stderr, "no secure random source\n"); return 1; }
        if (fileExists(argv[2]) || fileExists(argv[3])) { std::fprintf(stderr, "refusing to overwrite an existing key file\n"); return 1; }
        if (!writeNewFile(argv[2], seed + "\n") || !writeNewFile(argv[3], pk + "\n")) return 1;
        std::printf("public key: %s\nsecret key written to %s: keep it private and out of the repository\n", pk.c_str(), argv[2]);
        return 0;
    }
    if (cmd == "pubkey" && argc == 3) {
        std::string seed, pk;
        if (!loadSecret(argv[2], seed) || !publicKeyFromSeed(seed, pk)) return 1;
        std::printf("%s\n", pk.c_str());
        return 0;
    }
    if (cmd == "sign" && argc == 4) {
        std::string seed, text, sig, err;
        if (!loadSecret(argv[2], seed)) return 1;
        if (!readFile(argv[3], text)) { std::fprintf(stderr, "cannot read %s\n", argv[3]); return 1; }
        Manifest m;
        if (!parse(text, m, err)) { std::fprintf(stderr, "%s: %s\n", argv[3], err.c_str()); return 1; }
        if (!sign(text, seed, sig)) { std::fprintf(stderr, "signing failed\n"); return 1; }
        std::string sigPath = std::string(argv[3]) + ".sig";
        std::ofstream f(sigPath, std::ios::binary | std::ios::trunc);
        f << sig << "\n";
        f.close();
        if (!f) { std::fprintf(stderr, "cannot write %s\n", sigPath.c_str()); return 1; }
        std::printf("signed %s (version %s, %u files) -> %s\n", argv[3], m.version.c_str(), (unsigned)m.files.size(), sigPath.c_str());
        return 0;
    }
    if (cmd == "verify" && (argc == 4 || argc == 5)) {
        std::string pks, text, sig, err;
        if (!loadPublicKeys(argv[2], pks)) return 1;
        if (!readFile(argv[3], text)) { std::fprintf(stderr, "cannot read %s\n", argv[3]); return 1; }
        std::string sigPath = argc == 5 ? std::string(argv[4]) : std::string(argv[3]) + ".sig";
        if (!readFile(sigPath, sig)) { std::fprintf(stderr, "cannot read %s\n", sigPath.c_str()); return 1; }
        Manifest m;
        if (!parse(text, m, err)) { std::fprintf(stderr, "%s: %s\n", argv[3], err.c_str()); return 1; }
        if (!verifyAny(text, sig, pks)) { std::fprintf(stderr, "BAD signature\n"); return 1; }
        std::printf("good signature: version %s, %u files\n", m.version.c_str(), (unsigned)m.files.size());
        return 0;
    }
    return usage();
}
