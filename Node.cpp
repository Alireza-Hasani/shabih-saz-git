#include "Node.h"

#include <utility>

#include "Directory.h"

Node::Node(std::string name, Directory* parent)
    : name_(std::move(name)), parent_(parent) {}

const std::string& Node::getName() const {
    return name_;
}

Directory* Node::getParent() const {
    return parent_;
}

std::string Node::getPath() const {
    if (parent_ == nullptr) {
        return "/";
    }
    const std::string parentPath = parent_->getPath();
    if (parentPath == "/") {
        return "/" + name_;
    }
    return parentPath + "/" + name_;
}
