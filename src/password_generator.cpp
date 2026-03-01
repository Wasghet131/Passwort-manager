#include "password_generator.hpp"

#include <algorithm>
#include <array>
#include <openssl/rand.h>
#include <string>
#include <vector>

namespace {
char randomFrom(const std::string& alphabet) {
    unsigned int rnd = 0;
    RAND_bytes(reinterpret_cast<unsigned char*>(&rnd), sizeof(rnd));
    return alphabet[rnd % alphabet.size()];
}

void secureShuffle(std::string& s) {
    if (s.size() < 2) return;
    for (size_t i = s.size() - 1; i > 0; --i) {
        unsigned int rnd = 0;
        RAND_bytes(reinterpret_cast<unsigned char*>(&rnd), sizeof(rnd));
        std::swap(s[i], s[rnd % (i + 1)]);
    }
}
} // namespace

std::string generatePassword(const GeneratorOptions& options) {
    const std::string upper = "ABCDEFGHJKLMNPQRSTUVWXYZ";
    const std::string lower = "abcdefghijkmnopqrstuvwxyz";
    const std::string digits = "23456789";
    const std::string symbols = "!@#$%&*-_+=?";

    std::string alphabet;
    std::vector<std::string> requiredSets;

    if (options.useUpper) {
        alphabet += upper;
        requiredSets.push_back(upper);
    }
    if (options.useLower) {
        alphabet += lower;
        requiredSets.push_back(lower);
    }
    if (options.useDigits) {
        alphabet += digits;
        requiredSets.push_back(digits);
    }
    if (options.useSymbols) {
        alphabet += symbols;
        requiredSets.push_back(symbols);
    }

    if (alphabet.empty()) {
        return {};
    }

    const int targetLen = std::max(options.length, static_cast<int>(requiredSets.size()));
    std::string pwd;
    pwd.reserve(targetLen + 4);

    for (const auto& set : requiredSets) {
        pwd.push_back(randomFrom(set));
    }
    while (static_cast<int>(pwd.size()) < targetLen) {
        pwd.push_back(randomFrom(alphabet));
    }

    secureShuffle(pwd);

    if (options.appleStyle && targetLen >= 12) {
        // Lesbarer Stil ähnlich Apple: in 3er/4er Gruppen mit '-'.
        std::string grouped;
        for (size_t i = 0; i < pwd.size(); ++i) {
            grouped.push_back(pwd[i]);
            if ((i + 1) % 4 == 0 && i + 1 < pwd.size()) {
                grouped.push_back('-');
            }
        }
        return grouped;
    }

    return pwd;
}

int estimateStrengthScore(const std::string& password) {
    if (password.empty()) return 0;

    bool hasUpper = false;
    bool hasLower = false;
    bool hasDigit = false;
    bool hasSymbol = false;

    for (char c : password) {
        if (c >= 'A' && c <= 'Z') hasUpper = true;
        else if (c >= 'a' && c <= 'z') hasLower = true;
        else if (c >= '0' && c <= '9') hasDigit = true;
        else if (c != '-') hasSymbol = true;
    }

    int score = 0;
    score += std::min(static_cast<int>(password.size()) * 4, 60);
    score += hasUpper ? 10 : 0;
    score += hasLower ? 10 : 0;
    score += hasDigit ? 10 : 0;
    score += hasSymbol ? 10 : 0;
    return std::min(score, 100);
}
