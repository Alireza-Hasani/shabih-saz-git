#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "File.h"
#include "Node.h"

// A directory: owns its children (files and sub-directories).
// std::map keeps the names sorted in ASCII order, which is what `ls` needs.
class Directory : public Node {
public:
    Directory(std::string name, Directory* parent);

    bool isDirectory() const override;

    bool contains(const std::string& name) const;

    // These return nullptr when nothing matches.
    Node* find(const std::string& name) const;
    Directory* findDirectory(const std::string& name) const;
    File* findFile(const std::string& name) const;

    // Throw FileSystemException if the name already exists.
    Directory& addDirectory(const std::string& name);
    File& addFile(const std::string& name);

    // Throws FileSystemException if the name does not exist.
    void remove(const std::string& name);

    std::vector<std::string> listNames() const;
    const std::map<std::string, std::unique_ptr<Node>>& getChildren() const;
    bool isEmpty() const;

private:
    std::map<std::string, std::unique_ptr<Node>> children_;
};
