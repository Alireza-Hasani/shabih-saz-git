#pragma once

#include <optional>
#include <string>

// Global user configuration (git config user.name / user.email).
// It does not belong to any repository and works even before `git init`.
class GitConfig {
public:
    static constexpr const char* kUserNameKey = "user.name";
    static constexpr const char* kUserEmailKey = "user.email";

    // Generic entry point used by the command parser: set("user.name", "ali").
    // Throws GitError for unknown keys or empty values.
    void set(const std::string& key, const std::string& value);

    void setUserName(const std::string& name);
    void setUserEmail(const std::string& email);

    bool hasUserName() const;
    bool hasUserEmail() const;
    bool isComplete() const;  // both name and email are set

    // Throw GitError if the value has not been set yet.
    const std::string& getUserName() const;
    const std::string& getUserEmail() const;

private:
    static void validateValue(const std::string& key, const std::string& value);

    std::optional<std::string> userName_;
    std::optional<std::string> userEmail_;
};
