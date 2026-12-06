#pragma once

#include <string>
#include <vector>

// A path such as "/a/b", "a/b", "../c". It is pure text handling: it never
// touches the file system, so it can be used (and tested) on its own.
//
// Parsing drops empty parts and "." ("a//b/./c/" -> a, b, c) but keeps "..";
// use normalized() to resolve ".." lexically.
class Path {
public:
    Path() = default;  // the empty relative path, printed as "."
    explicit Path(const std::string& text);

    bool isAbsolute() const;
    bool isRoot() const;   // "/"
    bool isEmpty() const;  // relative path without components ("", ".")
    const std::vector<std::string>& components() const;

    // Resolves "." and ".." without looking at the file system.
    // "/.." stays "/", and leading ".." of a relative path are kept.
    Path normalized() const;

    // other is absolute -> other. Otherwise the parts of `other` are appended.
    Path join(const Path& other) const;

    // Path of this relative to `base`. Both must be absolute.
    // Example: /p/src/a.txt relative to /p  ->  src/a.txt
    Path relativeTo(const Path& base) const;

    // Everything except the last part (the root and empty paths return themselves).
    // Call normalized() first if the path may contain "..".
    Path parent() const;
    // The last part ("" for the root and for empty paths).
    std::string filename() const;

    std::string toString() const;

    bool operator==(const Path& other) const;
    bool operator!=(const Path& other) const;

    // A valid name for a single file or directory: only letters, digits,
    // '.', '-' and '_'; it can't be empty, "." or "..".
    static bool isValidName(const std::string& name);

private:
    bool absolute_ = false;
    std::vector<std::string> components_;
};
