#include "Path.h"

#include <cctype>
#include <sstream>

#include "Exceptions.h"

Path::Path(const std::string& text) : absolute_(!text.empty() && text.front() == '/') {
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, '/')) {
        if (!part.empty() && part != ".") {
            components_.push_back(part);
        }
    }
}

bool Path::isAbsolute() const {
    return absolute_;
}

bool Path::isRoot() const {
    return absolute_ && components_.empty();
}

bool Path::isEmpty() const {
    return !absolute_ && components_.empty();
}

const std::vector<std::string>& Path::components() const {
    return components_;
}

Path Path::normalized() const {
    Path result;
    result.absolute_ = absolute_;
    for (const std::string& part : components_) {
        if (part == "..") {
            if (!result.components_.empty() && result.components_.back() != "..") {
                result.components_.pop_back();
            } else if (!absolute_) {
                result.components_.push_back(part);
            }
            // For an absolute path the parent of the root is the root itself.
        } else {
            result.components_.push_back(part);
        }
    }
    return result;
}

Path Path::join(const Path& other) const {
    if (other.absolute_) {
        return other;
    }
    Path result = *this;
    result.components_.insert(result.components_.end(), other.components_.begin(),
                              other.components_.end());
    return result;
}

Path Path::relativeTo(const Path& base) const {
    if (!absolute_) {
        throw InvalidPathException("relativeTo", toString(), "path must be absolute");
    }
    if (!base.absolute_) {
        throw InvalidPathException("relativeTo", base.toString(), "base path must be absolute");
    }

    const Path target = normalized();
    const Path from = base.normalized();

    std::size_t common = 0;
    while (common < target.components_.size() && common < from.components_.size() &&
           target.components_[common] == from.components_[common]) {
        ++common;
    }

    Path result;
    for (std::size_t i = common; i < from.components_.size(); ++i) {
        result.components_.push_back("..");
    }
    for (std::size_t i = common; i < target.components_.size(); ++i) {
        result.components_.push_back(target.components_[i]);
    }
    return result;
}

Path Path::parent() const {
    Path result = *this;
    if (!result.components_.empty()) {
        result.components_.pop_back();
    }
    return result;
}

std::string Path::filename() const {
    return components_.empty() ? "" : components_.back();
}

std::string Path::toString() const {
    std::string text = absolute_ ? "/" : "";
    for (std::size_t i = 0; i < components_.size(); ++i) {
        if (i > 0) {
            text += '/';
        }
        text += components_[i];
    }
    return text.empty() ? "." : text;
}

bool Path::operator==(const Path& other) const {
    return absolute_ == other.absolute_ && components_ == other.components_;
}

bool Path::operator!=(const Path& other) const {
    return !(*this == other);
}

bool Path::isValidName(const std::string& name) {
    if (name.empty() || name == "." || name == "..") {
        return false;
    }
    for (char ch : name) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (!std::isalnum(c) && ch != '.' && ch != '-' && ch != '_') {
            return false;
        }
    }
    return true;
}
