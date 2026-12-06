#pragma once

#include <string>

#include "Types.h"

// The staging area (index): the snapshot that will become the next commit.
// It starts equal to the last commit's snapshot (or empty if there is none).
class StagingArea {
public:
    // Replaces the whole content (used after checkout / merge / fast-forward).
    void reset(const Snapshot& snapshot);

    // Adds the file or overwrites its staged content.
    void stageFile(const std::string& path, const FileContent& content);

    // Removes the file from staging. Returns false if it was not there.
    bool removeFile(const std::string& path);

    bool contains(const std::string& path) const;
    const FileContent* find(const std::string& path) const;  // nullptr if absent
    const Snapshot& getFiles() const;
    bool empty() const;

private:
    Snapshot files_;
};
