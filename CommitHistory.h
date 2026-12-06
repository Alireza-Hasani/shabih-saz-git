#pragma once

#include <ctime>
#include <deque>
#include <string>
#include <vector>

#include "Commit.h"
#include "Types.h"

// Stores every commit of one repository (of all branches) and hands out ids.
// Ids are sequential integers starting from 1.
class CommitHistory {
public:
    bool empty() const;
    int size() const;
    int getNextId() const;  // id the next created commit will get

    bool exists(int id) const;
    const Commit& get(int id) const;  // throws GitError if id does not exist

    // Creates a commit with the next id and stores it.
    // Throws GitError if one of the parents does not exist.
    // Returned reference stays valid for the lifetime of the history.
    const Commit& add(std::vector<int> parentIds,
                      std::string message,
                      std::string authorName,
                      std::string authorEmail,
                      std::time_t timestamp,
                      Snapshot snapshot);

    // All commits reachable from `startId` (including it), newest (largest id) first.
    // Empty result if startId is 0 or unknown.
    std::vector<const Commit*> getReachableFrom(int startId) const;

    // True if `ancestorId` is reachable from `descendantId` (a commit is its own ancestor).
    bool isAncestor(int ancestorId, int descendantId) const;

private:
    std::deque<Commit> commits_;  // commits_[id - 1]; deque keeps references stable
};
