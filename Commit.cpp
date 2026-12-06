#include "Commit.h"

#include <utility>

namespace {
// Indentation put before the commit message in `git log` output.
const std::string kMessageIndent = "";
}  // namespace

Commit::Commit(int id,
               std::vector<int> parentIds,
               std::string message,
               std::string authorName,
               std::string authorEmail,
               std::time_t timestamp,
               Snapshot snapshot)
    : id_(id),
      parentIds_(std::move(parentIds)),
      message_(std::move(message)),
      authorName_(std::move(authorName)),
      authorEmail_(std::move(authorEmail)),
      timestamp_(timestamp),
      snapshot_(std::move(snapshot)) {}

int Commit::getId() const { return id_; }

const std::vector<int>& Commit::getParentIds() const { return parentIds_; }

bool Commit::isRoot() const { return parentIds_.empty(); }

bool Commit::isMergeCommit() const { return parentIds_.size() > 1; }

const std::string& Commit::getMessage() const { return message_; }

const std::string& Commit::getAuthorName() const { return authorName_; }

const std::string& Commit::getAuthorEmail() const { return authorEmail_; }

std::time_t Commit::getTimestamp() const { return timestamp_; }

std::string Commit::getFormattedDate() const {
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &timestamp_);
#else
    localtime_r(&timestamp_, &tm);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);
    return buffer;
}

const Snapshot& Commit::getSnapshot() const { return snapshot_; }

const FileContent* Commit::findFile(const std::string& path) const {
    auto it = snapshot_.find(path);
    return it == snapshot_.end() ? nullptr : &it->second;
}

std::string Commit::toLogString() const {
    std::string out;
    out += "commit " + std::to_string(id_) + "\n";
    out += "Author: " + authorName_ + " <" + authorEmail_ + ">\n";
    out += "Date: " + getFormattedDate() + "\n";
    out += "\n";
    out += kMessageIndent + message_;
    return out;
}
