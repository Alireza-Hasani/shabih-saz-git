#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Directory.h"
#include "File.h"
#include "Path.h"
#include "PathResolver.h"

// The in-memory workspace: a tree of files and directories plus the
// current working directory. All shell operations act on the current directory,
// except `cd`, which accepts multi-level (absolute or relative) paths.
//
// Every failure is reported with a FileSystemException subclass
// (see Exceptions.h) and leaves the file system unchanged.
class FileSystem {
public:
    FileSystem();

    // Shell operations
    std::string pwd() const;
    void mkdir(const std::string& name);
    void cd(const std::string& path);
    std::vector<std::string> ls() const;
    void touch(const std::string& name);
    void write(const std::string& name, const std::string& text);   // echo "..." > name
    void append(const std::string& name, const std::string& text);  // echo "..." >> name
    const std::vector<std::string>& cat(const std::string& name) const;
    void rm(const std::string& name);

    // Path helpers (paths are relative to the current directory unless absolute)
    Node* findNode(const std::string& path) const;  // nullptr if it does not exist
    bool exists(const std::string& path) const;
    Path absolutePath(const std::string& path) const;  // normalized, no existence check

    Directory& root();
    const Directory& root() const;
    Directory& currentDirectory();
    const Directory& currentDirectory() const;

private:
    // Throws InvalidNameException unless Path::isValidName(name).
    static void validateName(const std::string& operation, const std::string& name);

    // Finds the file `name` in the current directory, creating it if needed.
    File& getOrCreateFile(const std::string& operation, const std::string& name);

    std::unique_ptr<Directory> root_;
    Directory* current_;  // non-owning, always points inside the tree
    PathResolver resolver_;
};
