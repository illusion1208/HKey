// Signed update manifest (H7): parsing and Ed25519 checks, shared by HKey.exe, hkey_sign and the tests.
// Platform-neutral (no Windows headers), so it builds and is tested on every platform.
//
// update.txt (UTF-8, LF line endings; the signature covers its exact bytes):
//   hkey-update 1
//   version 1.3.0
//   file HKey-1.3.0-x64-Setup.exe <sha256, 64 lowercase hex> <size in bytes>
//   file HKey-1.3.0-x64.exe <sha256> <size>
//   ...
// update.txt.sig: the 64-byte Ed25519 signature of update.txt, as 128 hex characters.
// Keys: the secret key is the 32-byte Ed25519 seed (64 hex characters), kept outside the repo; the public
// key (64 hex characters) is built into HKey from Windows/App/update_pubkey.txt.
#pragma once
#include <string>
#include <vector>

namespace hkey { namespace manifest {

struct FileEntry {
    std::string name;
    std::string sha256;          // 64 lowercase hex characters
    unsigned long long size = 0;
};

struct Manifest {
    std::string version;
    std::vector<FileEntry> files;
};

/// Parses update.txt. Unknown lines and '#' comments are ignored (room for later fields); a missing or
/// repeated version, a malformed or repeated file line, or another format number fail with `err` set.
bool parse(const std::string& text, Manifest& out, std::string& err);
const FileEntry* findFile(const Manifest& m, const std::string& name);

bool hexToBytes(const std::string& hex, std::vector<unsigned char>& out);  // even length, [0-9a-fA-F]
std::string bytesToHex(const unsigned char* data, size_t len);             // lowercase

/// True only when `sigHex` (128 hex characters, surrounding whitespace allowed) is a valid Ed25519
/// signature of exactly `message` by `publicKeyHex` (64 hex characters).
bool verify(const std::string& message, const std::string& sigHex, const std::string& publicKeyHex);
/// True when `sigHex` is a valid Ed25519 signature of `message` by any 64-hex public key in
/// `publicKeysList` (separated by ';', ',', or whitespace). Returns false if empty or any entry is invalid.
bool verifyAny(const std::string& message, const std::string& sigHex, const std::string& publicKeysList);

/// Signing side (hkey_sign and tests). `seedHex` is the 64-hex secret seed.
bool publicKeyFromSeed(const std::string& seedHex, std::string& publicKeyHexOut);
bool sign(const std::string& message, const std::string& seedHex, std::string& sigHexOut);
/// A fresh random seed from the system's secure random source; false if none is available.
bool generateSeed(std::string& seedHexOut);

}} // namespace hkey::manifest
