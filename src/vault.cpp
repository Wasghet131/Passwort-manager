#include "vault.hpp"

#include <array>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>

namespace {
constexpr int SALT_SIZE = 16;
constexpr int IV_SIZE = 12;
constexpr int TAG_SIZE = 16;
constexpr int KEY_SIZE = 32;
constexpr int PBKDF2_ITERATIONS = 120000;

bool deriveKey(const std::string& password, const unsigned char* salt, unsigned char* keyOut) {
    return PKCS5_PBKDF2_HMAC(
               password.c_str(),
               static_cast<int>(password.size()),
               salt,
               SALT_SIZE,
               PBKDF2_ITERATIONS,
               EVP_sha256(),
               KEY_SIZE,
               keyOut) == 1;
}

bool aesGcmEncrypt(const std::string& plaintext,
                   const unsigned char* key,
                   const unsigned char* iv,
                   std::vector<unsigned char>& ciphertext,
                   unsigned char* tag) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return false;

    int len = 0;
    int ciphertextLen = 0;
    ciphertext.resize(plaintext.size());

    bool ok = EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
              EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, IV_SIZE, nullptr) == 1 &&
              EVP_EncryptInit_ex(ctx, nullptr, nullptr, key, iv) == 1 &&
              EVP_EncryptUpdate(ctx,
                                ciphertext.data(),
                                &len,
                                reinterpret_cast<const unsigned char*>(plaintext.data()),
                                static_cast<int>(plaintext.size())) == 1;

    if (ok) {
        ciphertextLen = len;
        ok = EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len) == 1;
    }
    if (ok) {
        ciphertextLen += len;
        ok = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, TAG_SIZE, tag) == 1;
    }

    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return false;

    ciphertext.resize(ciphertextLen);
    return true;
}

bool aesGcmDecrypt(const std::vector<unsigned char>& ciphertext,
                   const unsigned char* key,
                   const unsigned char* iv,
                   const unsigned char* tag,
                   std::string& plaintextOut) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return false;

    int len = 0;
    int plaintextLen = 0;
    std::vector<unsigned char> plaintext(ciphertext.size());

    bool ok = EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1 &&
              EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, IV_SIZE, nullptr) == 1 &&
              EVP_DecryptInit_ex(ctx, nullptr, nullptr, key, iv) == 1 &&
              EVP_DecryptUpdate(ctx,
                                plaintext.data(),
                                &len,
                                ciphertext.data(),
                                static_cast<int>(ciphertext.size())) == 1;

    if (ok) {
        plaintextLen = len;
        ok = EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, TAG_SIZE, const_cast<unsigned char*>(tag)) == 1;
    }

    if (ok) {
        ok = EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) == 1;
    }

    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return false;

    plaintextLen += len;
    plaintextOut.assign(reinterpret_cast<char*>(plaintext.data()), static_cast<size_t>(plaintextLen));
    return true;
}
} // namespace

bool Vault::load(const std::string& path, const std::string& masterPassword, std::string& error) {
    entries_.clear();

    std::ifstream in(path, std::ios::binary);
    if (!in.good()) {
        return true; // new vault
    }

    std::vector<unsigned char> blob((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (blob.size() < SALT_SIZE + IV_SIZE + TAG_SIZE) {
        error = "Vault-Datei ist beschädigt.";
        return false;
    }

    const unsigned char* salt = blob.data();
    const unsigned char* iv = blob.data() + SALT_SIZE;
    const unsigned char* tag = blob.data() + SALT_SIZE + IV_SIZE;
    std::vector<unsigned char> ciphertext(blob.begin() + SALT_SIZE + IV_SIZE + TAG_SIZE, blob.end());

    std::array<unsigned char, KEY_SIZE> key{};
    if (!deriveKey(masterPassword, salt, key.data())) {
        error = "Key-Derivation fehlgeschlagen.";
        return false;
    }

    std::string plaintext;
    if (!aesGcmDecrypt(ciphertext, key.data(), iv, tag, plaintext)) {
        error = "Master-Passwort ist falsch oder Vault beschädigt.";
        return false;
    }

    auto json = nlohmann::json::parse(plaintext, nullptr, false);
    if (json.is_discarded() || !json.contains("entries") || !json["entries"].is_array()) {
        error = "Vault-Inhalt ist ungültig.";
        return false;
    }

    for (const auto& item : json["entries"]) {
        PasswordEntry e;
        e.title = item.value("title", "");
        e.username = item.value("username", "");
        e.password = item.value("password", "");
        e.website = item.value("website", "");
        e.notes = item.value("notes", "");
        e.updatedAt = item.value("updatedAt", "");
        entries_.push_back(std::move(e));
    }

    return true;
}

bool Vault::save(const std::string& path, const std::string& masterPassword, std::string& error) const {
    nlohmann::json j;
    j["entries"] = nlohmann::json::array();

    for (const auto& e : entries_) {
        j["entries"].push_back({
            {"title", e.title},
            {"username", e.username},
            {"password", e.password},
            {"website", e.website},
            {"notes", e.notes},
            {"updatedAt", e.updatedAt},
        });
    }

    const std::string plaintext = j.dump();

    std::array<unsigned char, SALT_SIZE> salt{};
    std::array<unsigned char, IV_SIZE> iv{};
    std::array<unsigned char, TAG_SIZE> tag{};
    std::array<unsigned char, KEY_SIZE> key{};

    if (RAND_bytes(salt.data(), SALT_SIZE) != 1 || RAND_bytes(iv.data(), IV_SIZE) != 1) {
        error = "Zufallszahlen konnten nicht erzeugt werden.";
        return false;
    }

    if (!deriveKey(masterPassword, salt.data(), key.data())) {
        error = "Key-Derivation fehlgeschlagen.";
        return false;
    }

    std::vector<unsigned char> ciphertext;
    if (!aesGcmEncrypt(plaintext, key.data(), iv.data(), ciphertext, tag.data())) {
        error = "Verschlüsselung fehlgeschlagen.";
        return false;
    }

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.good()) {
        error = "Vault-Datei konnte nicht geschrieben werden.";
        return false;
    }

    out.write(reinterpret_cast<const char*>(salt.data()), SALT_SIZE);
    out.write(reinterpret_cast<const char*>(iv.data()), IV_SIZE);
    out.write(reinterpret_cast<const char*>(tag.data()), TAG_SIZE);
    out.write(reinterpret_cast<const char*>(ciphertext.data()), static_cast<std::streamsize>(ciphertext.size()));

    return out.good();
}

std::vector<PasswordEntry>& Vault::entries() {
    return entries_;
}

const std::vector<PasswordEntry>& Vault::entries() const {
    return entries_;
}

std::string Vault::nowIso() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}
