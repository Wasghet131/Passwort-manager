#pragma once

#include <string>

struct GeneratorOptions {
    int length = 20;
    bool useUpper = true;
    bool useLower = true;
    bool useDigits = true;
    bool useSymbols = true;
    bool appleStyle = true;
};

std::string generatePassword(const GeneratorOptions& options);
int estimateStrengthScore(const std::string& password);
