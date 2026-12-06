#include "RepositoryStatus.h"

#include <sstream>

namespace {
// Indentation put before each file name inside a status section.
const std::string kEntryIndent = "";

const char* label(ChangeType type) {
    switch (type) {
        case ChangeType::NewFile: return "new file";
        case ChangeType::Modified: return "modified";
        case ChangeType::Deleted: return "deleted";
    }
    return "";
}
}  // namespace

bool RepositoryStatus::isClean() const {
    return staged.empty() && unstaged.empty() && untracked.empty();
}

std::string RepositoryStatus::toString() const {
    std::ostringstream out;
    out << branchLine;

    if (isClean()) {
        out << "\nnothing to commit, working tree clean";
        return out.str();
    }

    if (!staged.empty()) {
        out << "\n\nStaged changes:";
        for (const FileChange& change : staged) {
            out << "\n" << kEntryIndent << label(change.type) << ": " << change.path;
        }
    }
    if (!unstaged.empty()) {
        out << "\n\nModified (not staged):";
        for (const FileChange& change : unstaged) {
            out << "\n" << kEntryIndent << label(change.type) << ": " << change.path;
        }
    }
    if (!untracked.empty()) {
        out << "\n\nUntracked files:";
        for (const std::string& path : untracked) {
            out << "\n" << kEntryIndent << path;
        }
    }
    return out.str();
}
