#pragma once

#include <string>
#include <vector>

enum class ChangeType { NewFile, Modified, Deleted };

struct FileChange {
    std::string path;  // root-relative
    ChangeType type;
};

// Result of `git status`. Every list is sorted by path.
struct RepositoryStatus {
    std::string branchLine;               // "On branch main" or "HEAD detached at 3"
    std::vector<FileChange> staged;       // staging vs. last commit
    std::vector<FileChange> unstaged;     // working tree vs. staging (Modified / Deleted only)
    std::vector<std::string> untracked;   // in working tree, not in staging

    bool isClean() const;
    // Full text printed by `git status` (no trailing newline).
    std::string toString() const;
};
