#pragma once

#include <string>

class Directory;

// Base class of every entry in the file tree (file or directory).
class Node {
public:
    Node(std::string name, Directory* parent);
    virtual ~Node() = default;

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    const std::string& getName() const;
    Directory* getParent() const;

    virtual bool isDirectory() const = 0;

    // Absolute path of this node, starting from the root ("/").
    std::string getPath() const;

protected:
    std::string name_;
    Directory* parent_;  // non-owning; nullptr for the root
};
