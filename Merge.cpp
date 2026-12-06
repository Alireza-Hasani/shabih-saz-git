#include "Merge.h"

#include <algorithm>
#include <optional>

namespace GitFeatures {
namespace {

std::optional<std::string> lineAt(const Lines& lines, std::size_t index) {
    if (index >= lines.size()) return std::nullopt;
    return lines[index];
}

void appendLine(Lines& output, const std::optional<std::string>& line) {
    if (line.has_value()) output.push_back(*line);
}

Lines mergeFileLines(const Lines& base,
                     const Lines& current,
                     const Lines& target,
                     const std::string& branchName,
                     bool& hasConflict) {
    Lines result;
    const std::size_t count = std::max(base.size(),
                              std::max(current.size(), target.size()));

    for (std::size_t i = 0; i < count; ++i) {
        const auto b = lineAt(base, i);
        const auto c = lineAt(current, i);
        const auto t = lineAt(target, i);

        if (c == t) {
            appendLine(result, c);
        } else if (c == b) {
            appendLine(result, t);
        } else if (t == b) {
            appendLine(result, c);
        } else {
            hasConflict = true;
            result.push_back("<<<<<<< HEAD");
            appendLine(result, c);
            result.push_back("=======");
            appendLine(result, t);
            result.push_back(">>>>>>> " + branchName);
        }
    }
    return result;
}

} // namespace

FileMergeResult mergeSnapshots(const Snapshot& base,
                               const Snapshot& current,
                               const Snapshot& target,
                               const std::string& targetBranchName) {
    FileMergeResult result;
    std::set<std::string> allPaths;

    for (const auto& entry : base) allPaths.insert(entry.first);
    for (const auto& entry : current) allPaths.insert(entry.first);
    for (const auto& entry : target) allPaths.insert(entry.first);

    for (const std::string& path : allPaths) {
        const auto bIt = base.find(path);
        const auto cIt = current.find(path);
        const auto tIt = target.find(path);

        const bool inBase = bIt != base.end();
        const bool inCurrent = cIt != current.end();
        const bool inTarget = tIt != target.end();

        if (!inCurrent && !inTarget) continue;

        if (inBase && !inCurrent && inTarget) {
            if (tIt->second == bIt->second) continue;
            result.modifyDeleteConflicts.insert(path);
            result.snapshot[path] = tIt->second;
            continue;
        }

        if (inBase && inCurrent && !inTarget) {
            if (cIt->second == bIt->second) continue;
            result.modifyDeleteConflicts.insert(path);
            result.snapshot[path] = cIt->second;
            continue;
        }

        if (!inBase && inCurrent && !inTarget) {
            result.snapshot[path] = cIt->second;
            continue;
        }
        if (!inBase && !inCurrent && inTarget) {
            result.snapshot[path] = tIt->second;
            continue;
        }

        const Lines emptyLines;
        const Lines& baseLines = inBase ? bIt->second : emptyLines;
        bool conflict = false;
        result.snapshot[path] = mergeFileLines(
            baseLines, cIt->second, tIt->second, targetBranchName, conflict);

        if (conflict) result.contentConflicts.insert(path);
    }

    return result;
}

} // namespace GitFeatures
