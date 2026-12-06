#pragma once

#include <stdexcept>
#include <string>

// Base class of every error the program reports to the user.
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message) : std::runtime_error(message) {}
};

// Invalid command or invalid arguments (unknown command, wrong argument count, ...).
class CommandException : public AppException {
public:
    using AppException::AppException;
};

// Base class of all file system errors.
// The message has the form:  <operation>: '<target>': <reason>
// (the "<operation>: " part is omitted when the operation is empty).
class FileSystemException : public AppException {
public:
    FileSystemException(const std::string& operation, const std::string& target,
                        const std::string& reason)
        : AppException(buildMessage(operation, target, reason)),
          operation_(operation),
          target_(target) {}

    const std::string& operation() const { return operation_; }
    const std::string& target() const { return target_; }

private:
    static std::string buildMessage(const std::string& operation, const std::string& target,
                                    const std::string& reason) {
        std::string message;
        if (!operation.empty()) {
            message += operation + ": ";
        }
        message += "'" + target + "': " + reason;
        return message;
    }

    std::string operation_;
    std::string target_;
};

// A file or directory name contains forbidden characters (or is empty, "." or "..").
class InvalidNameException : public FileSystemException {
public:
    InvalidNameException(const std::string& operation, const std::string& name)
        : FileSystemException(operation, name,
                              "invalid name (only letters, digits, '.', '-' and '_' are allowed)") {}
};

// A path is malformed or can't be used the way it was requested.
class InvalidPathException : public FileSystemException {
public:
    InvalidPathException(const std::string& operation, const std::string& path,
                         const std::string& reason)
        : FileSystemException(operation, path, reason) {}
};

// The file, directory or path does not exist.
class NotFoundException : public FileSystemException {
public:
    NotFoundException(const std::string& operation, const std::string& path)
        : FileSystemException(operation, path, "no such file or directory") {}
};

// A file or directory with this name already exists.
class AlreadyExistsException : public FileSystemException {
public:
    AlreadyExistsException(const std::string& operation, const std::string& path)
        : FileSystemException(operation, path, "already exists") {}
};

// A directory was expected but a file was found.
class NotADirectoryException : public FileSystemException {
public:
    NotADirectoryException(const std::string& operation, const std::string& path)
        : FileSystemException(operation, path, "not a directory") {}
};

// A file was expected but a directory was found.
class IsADirectoryException : public FileSystemException {
public:
    IsADirectoryException(const std::string& operation, const std::string& path)
        : FileSystemException(operation, path, "is a directory") {}
};
