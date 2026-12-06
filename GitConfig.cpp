#include "GitConfig.h"

#include <algorithm>
#include <cctype>

#include "Errors.h"

void GitConfig::validateValue(const std::string& key, const std::string& value) {
    bool blank = std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    if (blank) {
        throw GitError("value of '" + key + "' must not be empty");
    }
}

void GitConfig::set(const std::string& key, const std::string& value) {
    if (key == kUserNameKey) {
        setUserName(value);
    } else if (key == kUserEmailKey) {
        setUserEmail(value);
    } else {
        throw GitError("unknown config key '" + key + "' (supported: user.name, user.email)");
    }
}

void GitConfig::setUserName(const std::string& name) {
    validateValue(kUserNameKey, name);
    userName_ = name;
}

void GitConfig::setUserEmail(const std::string& email) {
    validateValue(kUserEmailKey, email);
    userEmail_ = email;
}

bool GitConfig::hasUserName() const { return userName_.has_value(); }

bool GitConfig::hasUserEmail() const { return userEmail_.has_value(); }

bool GitConfig::isComplete() const { return hasUserName() && hasUserEmail(); }

const std::string& GitConfig::getUserName() const {
    if (!userName_) {
        throw GitError("user.name is not set; use: git config user.name \"<USERNAME>\"");
    }
    return *userName_;
}

const std::string& GitConfig::getUserEmail() const {
    if (!userEmail_) {
        throw GitError("user.email is not set; use: git config user.email \"<EMAIL>\"");
    }
    return *userEmail_;
}
