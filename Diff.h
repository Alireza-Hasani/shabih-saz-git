#pragma once

#include <map>
#include <string>
#include <vector>

namespace GitFeatures {

using Lines = std::vector<std::string>;
using Snapshot = std::map<std::string, Lines>;

// Compares the working-tree version with the staged version of one file.
// Throws std::runtime_error if the file is absent from either snapshot.
std::string makeDiff(const std::string& path,
                     const Snapshot& working,
                     const Snapshot& staged);

} // namespace GitFeatures
