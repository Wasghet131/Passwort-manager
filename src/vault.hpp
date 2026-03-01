#pragma once

#include <optional>
#include <string>
#include <vector>

struct PasswordEntry {
    std::string title;
    std::string username;
    std::string password;
    std::string website;
    std::string notes;
    std::string updatedAt;
};

class Vault {
public:
    bool load(const std::string& path, const std::string& masterPassword, std::string& error);
    bool save(const std::string& path, const std::string& masterPassword, std::string& error) const;

    std::vector<PasswordEntry>& entries();
    const std::vector<PasswordEntry>& entries() const;

    static std::string nowIso();

private:
    std::vector<PasswordEntry> entries_;
};
