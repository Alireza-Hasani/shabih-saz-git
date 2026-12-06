#include "FileSystem.h"

#include "Exceptions.h"

FileSystem::FileSystem()
    : root_(std::make_unique<Directory>("", nullptr)),
      current_(root_.get()),
      resolver_(*root_) {}

std::string FileSystem::pwd() const {
    return current_->getPath();
}

void FileSystem::mkdir(const std::string& name) {
    validateName("mkdir", name);
    if (current_->contains(name)) {
        throw AlreadyExistsException("mkdir", name);
    }
    current_->addDirectory(name);
}

void FileSystem::cd(const std::string& path) {
    // The current directory only changes if the whole path was resolved.
    current_ = &resolver_.resolveDirectory(Path(path), *current_, "cd");
}

std::vector<std::string> FileSystem::ls() const {
    return current_->listNames();
}

void FileSystem::touch(const std::string& name) {
    validateName("touch", name);
    Node* existing = current_->find(name);
    if (existing == nullptr) {
        current_->addFile(name);
    } else if (existing->isDirectory()) {
        throw IsADirectoryException("touch", name);
    }
    // An existing file is left untouched.
}

void FileSystem::write(const std::string& name, const std::string& text) {
    getOrCreateFile("echo", name).overwrite(text);
}

void FileSystem::append(const std::string& name, const std::string& text) {
    getOrCreateFile("echo", name).appendLine(text);
}

const std::vector<std::string>& FileSystem::cat(const std::string& name) const {
    Node* node = current_->find(name);
    if (node == nullptr) {
        throw NotFoundException("cat", name);
    }
    if (node->isDirectory()) {
        throw IsADirectoryException("cat", name);
    }
    return static_cast<File*>(node)->getLines();
}

void FileSystem::rm(const std::string& name) {
    Node* node = current_->find(name);
    if (node == nullptr) {
        throw NotFoundException("rm", name);
    }
    if (node->isDirectory()) {
        throw IsADirectoryException("rm", name);
    }
    current_->remove(name);
}

Node* FileSystem::findNode(const std::string& path) const {
    return resolver_.find(Path(path), *current_);
}

bool FileSystem::exists(const std::string& path) const {
    return findNode(path) != nullptr;
}

Path FileSystem::absolutePath(const std::string& path) const {
    const Path given(path);
    if (given.isAbsolute()) {
        return given.normalized();
    }
    return Path(pwd()).join(given).normalized();
}

Directory& FileSystem::root() { return *root_; }
const Directory& FileSystem::root() const { return *root_; }
Directory& FileSystem::currentDirectory() { return *current_; }
const Directory& FileSystem::currentDirectory() const { return *current_; }

void FileSystem::validateName(const std::string& operation, const std::string& name) {
    if (!Path::isValidName(name)) {
        throw InvalidNameException(operation, name);
    }
}

File& FileSystem::getOrCreateFile(const std::string& operation, const std::string& name) {
    validateName(operation, name);
    Node* existing = current_->find(name);
    if (existing == nullptr) {
        return current_->addFile(name);
    }
    if (existing->isDirectory()) {
        throw IsADirectoryException(operation, name);
    }
    return *static_cast<File*>(existing);
}
