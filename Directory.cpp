#include "Directory.h"

#include <utility>

#include "Exceptions.h"

Directory::Directory(std::string name, Directory* parent)
    : Node(std::move(name), parent) {}

bool Directory::isDirectory() const {
    return true;
}

bool Directory::contains(const std::string& name) const {
    return children_.find(name) != children_.end();
}

Node* Directory::find(const std::string& name) const {
    auto it = children_.find(name);
    return it == children_.end() ? nullptr : it->second.get();
}

Directory* Directory::findDirectory(const std::string& name) const {
    Node* node = find(name);
    if (node != nullptr && node->isDirectory()) {
        return static_cast<Directory*>(node);
    }
    return nullptr;
}

File* Directory::findFile(const std::string& name) const {
    Node* node = find(name);
    if (node != nullptr && !node->isDirectory()) {
        return static_cast<File*>(node);
    }
    return nullptr;
}

Directory& Directory::addDirectory(const std::string& name) {
    if (contains(name)) {
        throw AlreadyExistsException("", name);
    }
    auto directory = std::make_unique<Directory>(name, this);
    Directory& reference = *directory;
    children_.emplace(name, std::move(directory));
    return reference;
}

File& Directory::addFile(const std::string& name) {
    if (contains(name)) {
        throw AlreadyExistsException("", name);
    }
    auto file = std::make_unique<File>(name, this);
    File& reference = *file;
    children_.emplace(name, std::move(file));
    return reference;
}

void Directory::remove(const std::string& name) {
    if (children_.erase(name) == 0) {
        throw NotFoundException("", name);
    }
}

std::vector<std::string> Directory::listNames() const {
    std::vector<std::string> names;
    names.reserve(children_.size());
    for (const auto& entry : children_) {
        names.push_back(entry.first);
    }
    return names;
}

const std::map<std::string, std::unique_ptr<Node>>& Directory::getChildren() const {
    return children_;
}

bool Directory::isEmpty() const {
    return children_.empty();
}
