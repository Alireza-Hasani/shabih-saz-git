#pragma once

#include <string>

#include "Directory.h"
#include "Node.h"
#include "Path.h"

// Finds the node a Path points to inside a directory tree.
// Absolute paths start at the root, relative ones at `base`.
// ".." moves to the parent; the parent of the root is the root.
class PathResolver {
public:
    explicit PathResolver(Directory& root);

    // Throws NotFoundException or NotADirectoryException (when a file is used
    // as a middle part of the path). `operation` is only used in the message.
    Node& resolve(const Path& path, Directory& base, const std::string& operation) const;

    // Like resolve(), but the result must be a directory (else NotADirectoryException).
    Directory& resolveDirectory(const Path& path, Directory& base,
                                const std::string& operation) const;

    // Never throws: nullptr when the path does not lead to an existing node.
    Node* find(const Path& path, Directory& base) const;

private:
    enum class Status { Ok, NotFound, NotADirectory };
    Status walk(const Path& path, Directory& base, Node*& result) const;

    Directory& root_;
};
