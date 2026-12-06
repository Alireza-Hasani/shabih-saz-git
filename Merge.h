#pragma once

#include <map>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "Diff.h"

namespace GitFeatures {

enum class MergeKind {
    AlreadyUpToDate,
    FastForward,
    ThreeWay
};

struct FileMergeResult {
    Snapshot snapshot;
    std::set<std::string> contentConflicts;
    std::set<std::string> modifyDeleteConflicts;
};

struct MergePlan {
    MergeKind kind = MergeKind::ThreeWay;
    int currentCommitId = 0;
    int targetCommitId = 0;
    int commonAncestorId = 0; // 0 means no common ancestor
};

// Templates keep this header independent of the project's Types.h.
// The supplied history object must provide exists(id), get(id).getParentIds(),
// and isAncestor(ancestor, descendant), as CommitHistory already does.
template <typename History>
int findMergeBase(const History& history, int firstId, int secondId) {
    using DistanceMap = std::map<int, int>;

    auto distancesFrom = [&history](int startId) {
        DistanceMap distances;
        if (!history.exists(startId)) return distances;

        std::queue<int> pending;
        pending.push(startId);
        distances[startId] = 0;

        while (!pending.empty()) {
            const int id = pending.front();
            pending.pop();

            for (int parent : history.get(id).getParentIds()) {
                if (distances.find(parent) == distances.end()) {
                    distances[parent] = distances[id] + 1;
                    pending.push(parent);
                }
            }
        }
        return distances;
    };

    const DistanceMap first = distancesFrom(firstId);
    const DistanceMap second = distancesFrom(secondId);

    int bestId = 0;
    int bestDistance = 0;
    for (const auto& item : first) {
        const auto other = second.find(item.first);
        if (other == second.end()) continue;

        const int total = item.second + other->second;
        if (bestId == 0 || total < bestDistance ||
            (total == bestDistance && item.first > bestId)) {
            bestId = item.first;
            bestDistance = total;
        }
    }
    return bestId;
}

template <typename History>
MergePlan createMergePlan(const History& history,
                          int currentCommitId,
                          int targetCommitId) {
    if (currentCommitId != 0 && !history.exists(currentCommitId))
        throw std::runtime_error("current commit does not exist");
    if (targetCommitId != 0 && !history.exists(targetCommitId))
        throw std::runtime_error("target commit does not exist");

    MergePlan plan;
    plan.currentCommitId = currentCommitId;
    plan.targetCommitId = targetCommitId;

    if (currentCommitId == targetCommitId ||
        (currentCommitId != 0 && targetCommitId != 0 &&
         history.isAncestor(targetCommitId, currentCommitId))) {
        plan.kind = MergeKind::AlreadyUpToDate;
        return plan;
    }

    if (currentCommitId == 0 ||
        (targetCommitId != 0 &&
         history.isAncestor(currentCommitId, targetCommitId))) {
        plan.kind = MergeKind::FastForward;
        return plan;
    }

    plan.kind = MergeKind::ThreeWay;
    plan.commonAncestorId = findMergeBase(history, currentCommitId, targetCommitId);
    return plan;
}

// Compares lines at the same line number and places standard conflict markers
// in the result for lines changed differently by both branches.
FileMergeResult mergeSnapshots(const Snapshot& base,
                               const Snapshot& current,
                               const Snapshot& target,
                               const std::string& targetBranchName);

} // namespace GitFeatures
