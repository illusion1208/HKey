// Tests for the signed update manifest (H7): RFC 8032 Ed25519 vectors through TweetNaCl, sign/verify
// round trips, tampering, and the update.txt parser. Exit code = number of failures.
#include "UpdateManifest.h"
#include <cstdio>
#include <string>

using namespace hkey::manifest;

static int failed = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); failed++; } } while (0)

static std::string fromHex(const std::string& hex) {
    std::vector<unsigned char> b;
    hexToBytes(hex, b);
    return std::string(b.begin(), b.end());
}

int main() {
    // RFC 8032 section 7.1, TEST 1 (empty message) and TEST 2 (one byte)
    const std::string sk1 = "9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60";
    const std::string pk1 = "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a";
    const std::string sig1 = "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b";
    const std::string sk2 = "4ccd089b28ff96da9db6c346ec114e0f5b8a319f35aba624da8cf6ed4fb8a6fb";
    const std::string pk2 = "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c";
    const std::string msg2 = fromHex("72");
    const std::string sig2 = "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11d8c387b2eaeb4302aeeb00d291612bb0c00";

    std::string pk, sig;
    CHECK(publicKeyFromSeed(sk1, pk) && pk == pk1);
    CHECK(publicKeyFromSeed(sk2, pk) && pk == pk2);
    CHECK(sign("", sk1, sig) && sig == sig1);
    CHECK(sign(msg2, sk2, sig) && sig == sig2);
    CHECK(verify("", sig1, pk1));
    CHECK(verify(msg2, sig2, pk2));
    CHECK(verify(msg2, "  " + sig2 + "\r\n", "\t" + pk2 + "\n"));  // whitespace around file contents
    CHECK(!verify(msg2, sig2, pk1));                                // wrong key
    CHECK(!verify("s", sig2, pk2));                                 // other message
    CHECK(!verify(msg2 + "x", sig2, pk2));                          // appended byte
    std::string badSig = sig2; badSig[10] = badSig[10] == '0' ? '1' : '0';
    CHECK(!verify(msg2, badSig, pk2));                              // flipped signature bit
    CHECK(!verify(msg2, sig2.substr(0, 126), pk2));                 // short signature
    CHECK(!verify(msg2, sig2, pk2.substr(0, 62)));                  // short key
    CHECK(!verify(msg2, sig2 + "00", pk2));                         // long signature
    CHECK(!verify(msg2, std::string(128, 'z'), pk2));               // not hex
    CHECK(!publicKeyFromSeed("abc", pk));
    CHECK(!sign("x", std::string(64, 'g'), sig));

    // A fresh key: round trip, and a signature never verifies a changed manifest
    std::string seed, pkNew;
    CHECK(generateSeed(seed) && seed.size() == 64 && seed != sk1);
    CHECK(publicKeyFromSeed(seed, pkNew) && pkNew.size() == 64);
    const std::string text =
        "hkey-update 1\n"
        "version 1.3.0\n"
        "file HKey-1.3.0-x64-Setup.exe 0123456789ABCDEF0123456789abcdef0123456789abcdef0123456789abcdef 2345678\n"
        "file HKey-1.3.0-x64.exe aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 1234\n";
    CHECK(sign(text, seed, sig) && verify(text, sig, pkNew));
    std::string changed = text; changed.replace(changed.find("1.3.0"), 5, "1.3.1");
    CHECK(!verify(changed, sig, pkNew));
    CHECK(!verify(text, sig, pk1));

    // Multi-key rotation (verifyAny)
    CHECK(verifyAny(text, sig, pkNew));
    CHECK(verifyAny(text, sig, pkNew + ";" + pk1));
    CHECK(verifyAny(text, sig, pk1 + "\n" + pkNew + "\n"));
    CHECK(!verifyAny(text, sig, pk1 + ";" + pk2));
    CHECK(!verifyAny(text, sig, ""));
    CHECK(!verifyAny(text, sig, "  ; \n "));
    CHECK(!verifyAny(text, sig, pkNew + ";nothex"));

    // Parser
    Manifest m;
    std::string err;
    CHECK(parse(text, m, err));
    CHECK(m.version == "1.3.0" && m.files.size() == 2);
    const FileEntry* f = findFile(m, "HKey-1.3.0-x64-Setup.exe");
    CHECK(f && f->size == 2345678 && f->sha256 == "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    CHECK(findFile(m, "HKey-1.3.0-arm64.exe") == nullptr);
    CHECK(parse("# comment\r\nhkey-update 1\r\nversion 2.0.0\r\nnotes later field\r\nfile a.exe " + std::string(64, 'b') + " 1\r\n", m, err));
    CHECK(m.version == "2.0.0" && m.files.size() == 1 && m.files[0].name == "a.exe");
    const std::string line = "file a.exe " + std::string(64, 'b') + " 10\n";
    CHECK(!parse("", m, err));
    CHECK(!parse("hkey-update 2\nversion 1\n" + line, m, err));                 // other format
    CHECK(!parse("version 1\n" + line, m, err));                                // no header
    CHECK(!parse("hkey-update 1\n" + line, m, err));                            // no version
    CHECK(!parse("hkey-update 1\nversion 1\n", m, err));                        // no files
    CHECK(!parse("hkey-update 1\nversion 1\nversion 2\n" + line, m, err));      // two versions
    CHECK(!parse("hkey-update 1\nversion 1\n" + line + line, m, err));          // same file twice
    CHECK(!parse("hkey-update 1\nversion 1\nfile a.exe abc 10\n", m, err));     // short hash
    CHECK(!parse("hkey-update 1\nversion 1\nfile a.exe " + std::string(64, 'x') + " 10\n", m, err));
    CHECK(!parse("hkey-update 1\nversion 1\nfile a.exe " + std::string(64, 'b') + " 0\n", m, err));
    CHECK(!parse("hkey-update 1\nversion 1\nfile a.exe " + std::string(64, 'b') + " -5\n", m, err));
    CHECK(!parse("hkey-update 1\nversion 1\nfile a.exe " + std::string(64, 'b') + " 10 extra\n", m, err));

    if (failed) std::printf("update_manifest_test: %d FAILED\n", failed);
    else std::printf("update_manifest_test: all passed\n");
    return failed;
}
