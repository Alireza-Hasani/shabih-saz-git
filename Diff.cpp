#include "Diff.h"

#include <algorithm>
#include <stdexcept>

namespace GitFeatures {

std::string makeDiff(const std::string& path,
                     const Snapshot& working,
                     const Snapshot& staged) {
    const auto workIt = working.find(path);
    if (workIt == working.end()) {
        throw std::runtime_error("file '" + path + "' does not exist");
    }

    const auto stageIt = staged.find(path);
    if (stageIt == staged.end()) {
        throw std::runtime_error("file '" + path + "' is untracked");
    }

    const Lines& oldLines = stageIt->second;
    const Lines& newLines = workIt->second;

    std::string output;
    const std::size_t count = std::max(oldLines.size(), newLines.size());

    for (std::size_t i = 0; i < count; ++i) {
        const bool hasOld = i < oldLines.size();
        const bool hasNew = i < newLines.size();

        if (hasOld && hasNew && oldLines[i] == newLines[i]) {
            continue;
        }

        if (!output.empty()) {
            output += "\n";
        }

        output += "Line " + std::to_string(i + 1) + ":\n";

        if (hasOld) {
            output += "- " + oldLines[i] + "\n";
        }
        if (hasNew) {
            output += "+ " + newLines[i];
        } else if (!output.empty() && output.back() == '\n') {
            output.pop_back();
        }
    }

    return output;
}

} // namespace GitFeatures
