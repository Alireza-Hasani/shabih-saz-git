#include "PathResolver.h"

#include "Exceptions.h"

PathResolver::PathResolver(Directory& root) : root_(root) {}

PathResolver::Status PathResolver::walk(const Path& path, Directory& base, Node*& result) const {
    Node* node = path.isAbsolute() ? static_cast<Node*>(&root_) : static_cast<Node*>(&base);

    for (const std::string& part : path.components()) {
        if (!node->isDirectory()) {
            return Status::NotADirectory;
        }
        auto* directory = static_cast<Directory*>(node);

        if (part == "..") {
            node = (directory->getParent() != nullptr) ? directory->getParent() : directory;
            continue;
        }

        Node* child = directory->find(part);
        if (child == nullptr) {
            return Status::NotFound;
        }
        node = child;
    }

    result = node;
    return Status::Ok;
}

Node& PathResolver::resolve(const Path& path, Directory& base,
                            const std::string& operation) const {
    Node* node = nullptr;
    switch (walk(path, base, node)) {
        case Status::Ok:
            return *node;
        case Status::NotADirectory:
            throw NotADirectoryException(operation, path.toString());
        case Status::NotFound:
            break;
    }
    throw NotFoundException(operation, path.toString());
}

Directory& PathResolver::resolveDirectory(const Path& path, Directory& base,
                                          const std::string& operation) const {
    Node& node = resolve(path, base, operation);
    if (!node.isDirectory()) {
        throw NotADirectoryException(operation, path.toString());
    }
    return static_cast<Directory&>(node);
}

Node* PathResolver::find(const Path& path, Directory& base) const {
    Node* node = nullptr;
    return walk(path, base, node) == Status::Ok ? node : nullptr;
}
