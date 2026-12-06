#pragma once

#include <ctime>
#include <string>
#include <vector>

#include "Types.h"

// An immutable commit object: a full snapshot of the project plus metadata.
class Commit {
public:
    Commit(int id,
           std::vector<int> parentIds,
           std::string message,
           std::string authorName,
           std::string authorEmail,
           std::time_t timestamp,
           Snapshot snapshot);

    int getId() const;
    // Empty for the first commit, one parent for a normal commit,
    // two parents for a merge commit.
    const std::vector<int>& getParentIds() const;
    bool isRoot() const;
    bool isMergeCommit() const;

    const std::string& getMessage() const;
    const std::string& getAuthorName() const;
    const std::string& getAuthorEmail() const;
    std::time_t getTimestamp() const;
    std::string getFormattedDate() const;  // "YYYY-MM-DD HH:MM:SS"

    const Snapshot& getSnapshot() const;
    const FileContent* findFile(const std::string& path) const;  // nullptr if absent

    // Text used by `git log`:
    //   commit <ID>
    //   Author: <NAME> <<EMAIL>>
    //   Date: <DATE>
    //
    //   <MESSAGE>
    std::string toLogString() const;

private:
    int id_;
    std::vector<int> parentIds_;
    std::string message_;
    std::string authorName_;
    std::string authorEmail_;
    std::time_t timestamp_;
    Snapshot snapshot_;
};
