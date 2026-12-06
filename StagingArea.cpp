#include "StagingArea.h"

void StagingArea::reset(const Snapshot& snapshot) { files_ = snapshot; }

void StagingArea::stageFile(const std::string& path, const FileContent& content) {
    files_[path] = content;
}

bool StagingArea::removeFile(const std::string& path) { return files_.erase(path) > 0; }

bool StagingArea::contains(const std::string& path) const {
    return files_.find(path) != files_.end();
}

const FileContent* StagingArea::find(const std::string& path) const {
    auto it = files_.find(path);
    return it == files_.end() ? nullptr : &it->second;
}

const Snapshot& StagingArea::getFiles() const { return files_; }

bool StagingArea::empty() const { return files_.empty(); }
