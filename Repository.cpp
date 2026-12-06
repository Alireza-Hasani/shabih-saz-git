#include "Repository.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <set>
#include <utility>

#include "Errors.h"

namespace {

// Markers used by `git branch`.
const std::string kCurrentBranchMarker = "* ";
const std::string kOtherBranchMarker = "  ";

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

// Two paths cannot live together in a working tree if they are equal or one of
// them is a directory prefix of the other ("a" file vs "a/b" file).
bool pathsCollide(const std::string& first, const std::string& second) {
    return first == second || startsWith(first, second + "/") || startsWith(second, first + "/");
}

}  // namespace

std::string CommitResult::toString() const {
    switch (status) {
        case Status::Created:
            return "[" + branchName + " " + std::to_string(commitId) + "] " + message;
        case Status::NothingToCommit:
            return "nothing to commit, working tree clean";
        case Status::NoChangesAdded:
            return "no changes added to commit";
    }
    return "";
}

std::string CheckoutResult::toString() const {
    switch (kind) {
        case Kind::AlreadyOnBranch:
            return "Already on '" + branchName + "'";
        case Kind::SwitchedToBranch:
            return "Switched to branch '" + branchName + "'";
        case Kind::DetachedHead:
            return "HEAD is now at " + std::to_string(commitId) + " " + commitMessage;
    }
    return "";
}

Repository::Repository(std::string rootPath) : rootPath_(std::move(rootPath)) {
    if (rootPath_.empty() || rootPath_.front() != '/') {
        throw GitError("repository root must be an absolute path");
    }
    while (rootPath_.size() > 1 && rootPath_.back() == '/') {
        rootPath_.pop_back();
    }
    currentBranch_ = kDefaultBranch;
    branches_[currentBranch_] = 0;
}

// ---------------------------------------------------------------- location

const std::string& Repository::getRootPath() const { return rootPath_; }

bool Repository::contains(const std::string& absolutePath) const {
    if (absolutePath == rootPath_) {
        return true;
    }
    std::string prefix = (rootPath_ == "/") ? "/" : rootPath_ + "/";
    return startsWith(absolutePath, prefix);
}

std::string Repository::toRelativePath(const std::string& absolutePath) const {
    if (!contains(absolutePath)) {
        throw GitError("'" + absolutePath + "' is outside of the repository");
    }
    if (absolutePath == rootPath_) {
        return "";
    }
    std::size_t prefixLength = (rootPath_ == "/") ? 1 : rootPath_.size() + 1;
    return absolutePath.substr(prefixLength);
}

// ------------------------------------------------------------ HEAD access

bool Repository::isDetached() const { return detached_; }

const std::string& Repository::getCurrentBranch() const {
    if (detached_) {
        throw GitError("HEAD is detached; there is no current branch");
    }
    return currentBranch_;
}

int Repository::getHeadCommitId() const {
    return detached_ ? detachedCommitId_ : branches_.at(currentBranch_);
}

const Commit* Repository::getHeadCommit() const {
    int id = getHeadCommitId();
    return id == 0 ? nullptr : &history_.get(id);
}

const Snapshot& Repository::snapshotOf(int commitId) const {
    static const Snapshot kEmpty;
    return commitId == 0 ? kEmpty : history_.get(commitId).getSnapshot();
}

const Snapshot& Repository::getHeadSnapshot() const { return snapshotOf(getHeadCommitId()); }

const std::map<std::string, int>& Repository::getBranches() const { return branches_; }

const StagingArea& Repository::getStagingArea() const { return staging_; }

const CommitHistory& Repository::getHistory() const { return history_; }

// ---------------------------------------------------------------- staging

void Repository::add(const std::string& path, const Snapshot& working) {
    auto it = working.find(path);
    if (it != working.end()) {
        staging_.stageFile(path, it->second);
    } else if (staging_.contains(path)) {
        staging_.removeFile(path);  // deleted in the working tree -> stage the deletion
    } else {
        throw GitError("pathspec '" + path + "' did not match any files");
    }
}

void Repository::addAll(const std::string& dirPath, const Snapshot& working) {
    const std::string prefix = dirPath.empty() ? "" : dirPath + "/";

    for (const auto& [path, content] : working) {
        if (startsWith(path, prefix)) {
            staging_.stageFile(path, content);
        }
    }

    std::vector<std::string> deleted;
    for (const auto& entry : staging_.getFiles()) {
        if (startsWith(entry.first, prefix) && working.find(entry.first) == working.end()) {
            deleted.push_back(entry.first);
        }
    }
    for (const std::string& path : deleted) {
        staging_.removeFile(path);
    }
}

void Repository::reset(const std::string& path, const Snapshot& working) {
    const Snapshot& head = getHeadSnapshot();
    auto inHead = head.find(path);

    if (inHead == head.end() && !staging_.contains(path) && working.find(path) == working.end()) {
        throw GitError("pathspec '" + path + "' did not match any files");
    }

    if (inHead != head.end()) {
        staging_.stageFile(path, inHead->second);
    } else {
        staging_.removeFile(path);
    }
}

// ----------------------------------------------------------------- commit

CommitResult Repository::commit(const std::string& message,
                                const GitConfig& config,
                                const Snapshot& working) {
    if (!config.isComplete()) {
        throw GitError("author identity unknown; set user.name and user.email with 'git config' first");
    }
    if (detached_) {
        throw GitError("cannot commit in detached HEAD state; checkout a branch first");
    }
    if (message.empty()) {
        throw GitError("aborting commit due to empty commit message");
    }

    if (staging_.getFiles() == getHeadSnapshot()) {
        CommitResult result;
        // The working tree is clean exactly when it equals the staging area.
        result.status = (staging_.getFiles() == working) ? CommitResult::Status::NothingToCommit
                                                         : CommitResult::Status::NoChangesAdded;
        return result;
    }

    std::vector<int> parents;
    if (int headId = getHeadCommitId(); headId != 0) {
        parents.push_back(headId);
    }
    return createCommit(message, config, std::move(parents));
}

CommitResult Repository::createCommit(const std::string& message,
                                      const GitConfig& config,
                                      std::vector<int> parentIds) {
    const Commit& created = history_.add(std::move(parentIds), message, config.getUserName(),
                                         config.getUserEmail(), std::time(nullptr),
                                         staging_.getFiles());
    branches_[currentBranch_] = created.getId();

    CommitResult result;
    result.status = CommitResult::Status::Created;
    result.commitId = created.getId();
    result.branchName = currentBranch_;
    result.message = message;
    return result;
}

// ----------------------------------------------------------------- status

RepositoryStatus Repository::status(const Snapshot& working) const {
    RepositoryStatus result;
    result.branchLine = detached_ ? "HEAD detached at " + std::to_string(detachedCommitId_)
                                  : "On branch " + currentBranch_;

    const Snapshot& head = getHeadSnapshot();
    const Snapshot& staged = staging_.getFiles();

    // Staged changes: staging vs. last commit.
    std::set<std::string> paths;
    for (const auto& entry : head) paths.insert(entry.first);
    for (const auto& entry : staged) paths.insert(entry.first);
    for (const std::string& path : paths) {
        auto inHead = head.find(path);
        auto inStaged = staged.find(path);
        if (inHead == head.end()) {
            result.staged.push_back({path, ChangeType::NewFile});
        } else if (inStaged == staged.end()) {
            result.staged.push_back({path, ChangeType::Deleted});
        } else if (inHead->second != inStaged->second) {
            result.staged.push_back({path, ChangeType::Modified});
        }
    }

    // Modified (not staged): staged files that changed or vanished in the working tree.
    for (const auto& [path, content] : staged) {
        auto inWorking = working.find(path);
        if (inWorking == working.end()) {
            result.unstaged.push_back({path, ChangeType::Deleted});
        } else if (inWorking->second != content) {
            result.unstaged.push_back({path, ChangeType::Modified});
        }
    }

    // Untracked: in the working tree but not in staging.
    for (const auto& entry : working) {
        if (!staged.count(entry.first)) {
            result.untracked.push_back(entry.first);
        }
    }
    return result;
}

bool Repository::hasUncommittedChanges(const Snapshot& working) const {
    RepositoryStatus current = status(working);
    return !current.staged.empty() || !current.unstaged.empty();
}

// -------------------------------------------------------------------- log

std::vector<const Commit*> Repository::log() const {
    int headId = getHeadCommitId();
    if (headId == 0) {
        throw GitError("your current branch '" + currentBranch_ +
                       "' does not have any commits yet");
    }
    return history_.getReachableFrom(headId);
}

std::string Repository::formatLog() const {
    std::string out;
    for (const Commit* commit : log()) {
        if (!out.empty()) {
            out += "\n\n";
        }
        out += commit->toLogString();
    }
    return out;
}

// --------------------------------------------------------------- branches

bool Repository::isCommitId(const std::string& text) {
    return !text.empty() && std::all_of(text.begin(), text.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

bool Repository::isValidBranchName(const std::string& name) {
    if (name.empty() || isCommitId(name)) {
        return false;
    }
    return std::none_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
}

bool Repository::branchExists(const std::string& name) const {
    return branches_.find(name) != branches_.end();
}

void Repository::createBranch(const std::string& name) {
    int headId = getHeadCommitId();
    if (headId == 0) {
        throw GitError("cannot create a branch: there are no commits yet");
    }
    if (branchExists(name)) {
        throw GitError("branch '" + name + "' already exists");
    }
    if (!isValidBranchName(name)) {
        throw GitError("'" + name + "' is not a valid branch name");
    }
    branches_[name] = headId;
}

void Repository::deleteBranch(const std::string& name) {
    if (!branchExists(name)) {
        throw GitError("branch '" + name + "' does not exist");
    }
    if (!detached_ && name == currentBranch_) {
        throw GitError("cannot delete branch '" + name + "' because it is currently checked out");
    }
    branches_.erase(name);
}

std::string Repository::formatBranchList() const {
    std::string out;
    for (const auto& entry : branches_) {
        if (!out.empty()) {
            out += "\n";
        }
        bool isCurrent = !detached_ && entry.first == currentBranch_;
        out += (isCurrent ? kCurrentBranchMarker : kOtherBranchMarker) + entry.first;
    }
    return out;
}

// --------------------------------------------------------------- checkout

WorkingTreeChanges Repository::prepareSwitch(int targetCommitId, const Snapshot& working) const {
    if (hasUncommittedChanges(working)) {
        throw GitError("you have uncommitted changes; commit or discard them before checkout");
    }

    // The working tree is clean, so its tracked files are exactly the HEAD snapshot.
    const Snapshot& current = getHeadSnapshot();
    const Snapshot& target = snapshotOf(targetCommitId);

    std::vector<std::string> untracked;
    for (const auto& entry : working) {
        if (!staging_.contains(entry.first)) {
            untracked.push_back(entry.first);
        }
    }

    WorkingTreeChanges changes;
    for (const auto& entry : current) {
        if (target.find(entry.first) == target.end()) {
            changes.removed.push_back(entry.first);
        }
    }
    for (const auto& [path, content] : target) {
        auto inCurrent = current.find(path);
        if (inCurrent == current.end()) {
            for (const std::string& untrackedPath : untracked) {
                if (pathsCollide(untrackedPath, path)) {
                    throw GitError("untracked file '" + untrackedPath +
                                   "' would be overwritten by checkout; move or remove it first");
                }
            }
            changes.written[path] = content;
        } else if (inCurrent->second != content) {
            changes.written[path] = content;
        }
    }
    return changes;
}

CheckoutResult Repository::checkout(const std::string& target, const Snapshot& working) {
    if (!isCommitId(target)) {
        return checkoutBranch(target, working);
    }
    // Too many digits for an int can never be an existing commit id.
    int commitId = target.size() > 9 ? 0 : std::stoi(target);
    if (!history_.exists(commitId)) {
        throw GitError("commit '" + target + "' does not exist");
    }
    return checkoutCommit(commitId, working);
}

CheckoutResult Repository::checkoutBranch(const std::string& name, const Snapshot& working) {
    auto branch = branches_.find(name);
    if (branch == branches_.end()) {
        throw GitError("branch '" + name + "' does not exist");
    }

    CheckoutResult result;
    result.branchName = name;
    if (!detached_ && currentBranch_ == name) {
        result.kind = CheckoutResult::Kind::AlreadyOnBranch;
        result.commitId = branch->second;
        return result;
    }

    int targetId = branch->second;
    result.changes = prepareSwitch(targetId, working);  // throws before anything is modified

    staging_.reset(snapshotOf(targetId));
    detached_ = false;
    detachedCommitId_ = 0;
    currentBranch_ = name;

    result.kind = CheckoutResult::Kind::SwitchedToBranch;
    result.commitId = targetId;
    if (targetId != 0) {
        result.commitMessage = history_.get(targetId).getMessage();
    }
    return result;
}

CheckoutResult Repository::checkoutCommit(int commitId, const Snapshot& working) {
    if (!history_.exists(commitId)) {
        throw GitError("commit '" + std::to_string(commitId) + "' does not exist");
    }

    CheckoutResult result;
    result.changes = prepareSwitch(commitId, working);  // throws before anything is modified

    staging_.reset(snapshotOf(commitId));
    detached_ = true;
    detachedCommitId_ = commitId;
    currentBranch_.clear();

    result.kind = CheckoutResult::Kind::DetachedHead;
    result.commitId = commitId;
    result.commitMessage = history_.get(commitId).getMessage();
    return result;
}
