#include "CommitHistory.h"

#include <algorithm>
#include <utility>

#include "Errors.h"

bool CommitHistory::empty() const { return commits_.empty(); }

int CommitHistory::size() const { return static_cast<int>(commits_.size()); }

int CommitHistory::getNextId() const { return size() + 1; }

bool CommitHistory::exists(int id) const { return id >= 1 && id <= size(); }

const Commit& CommitHistory::get(int id) const {
    if (!exists(id)) {
        throw GitError("commit " + std::to_string(id) + " does not exist");
    }
    return commits_[static_cast<std::size_t>(id - 1)];
}

const Commit& CommitHistory::add(std::vector<int> parentIds,
                                 std::string message,
                                 std::string authorName,
                                 std::string authorEmail,
                                 std::time_t timestamp,
                                 Snapshot snapshot) {
    for (int parentId : parentIds) {
        if (!exists(parentId)) {
            throw GitError("parent commit " + std::to_string(parentId) + " does not exist");
        }
    }
    int id = getNextId();
    commits_.emplace_back(id, std::move(parentIds), std::move(message), std::move(authorName),
                          std::move(authorEmail), timestamp, std::move(snapshot));
    return commits_.back();
}

std::vector<const Commit*> CommitHistory::getReachableFrom(int startId) const {
    std::vector<const Commit*> result;
    if (!exists(startId)) {
        return result;
    }

    std::vector<bool> visited(commits_.size() + 1, false);
    std::vector<int> pending{startId};
    visited[static_cast<std::size_t>(startId)] = true;

    while (!pending.empty()) {
        int id = pending.back();
        pending.pop_back();
        const Commit& commit = get(id);
        result.push_back(&commit);
        for (int parentId : commit.getParentIds()) {
            if (!visited[static_cast<std::size_t>(parentId)]) {
                visited[static_cast<std::size_t>(parentId)] = true;
                pending.push_back(parentId);
            }
        }
    }

    std::sort(result.begin(), result.end(),
              [](const Commit* a, const Commit* b) { return a->getId() > b->getId(); });
    return result;
}

bool CommitHistory::isAncestor(int ancestorId, int descendantId) const {
    if (!exists(ancestorId) || !exists(descendantId)) {
        return false;
    }
    for (const Commit* commit : getReachableFrom(descendantId)) {
        if (commit->getId() == ancestorId) {
            return true;
        }
    }
    return false;
}
