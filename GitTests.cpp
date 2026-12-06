#include "Diff.h"
#include "Merge.h"

#include <cassert>
#include <iostream>

using namespace GitFeatures;

static void testDiffChangedAndAddedLines() {
    Snapshot staged{
        {"a.txt", {"hello", "world", "end"}}
    };
    Snapshot working{
        {"a.txt", {"hello", "hello world", "end", "new last line"}}
    };

    const std::string expected =
        "Line 2:\n- world\n+ hello world\n"
        "Line 4:\n+ new last line";

    assert(makeDiff("a.txt", working, staged) == expected);
}

static void testDiffNoChanges() {
    Snapshot staged{{"a.txt", {"one", "two"}}};
    Snapshot working = staged;
    assert(makeDiff("a.txt", working, staged).empty());
}

static void testDiffUntrackedThrows() {
    Snapshot staged;
    Snapshot working{{"new.txt", {"hello"}}};

    bool thrown = false;
    try {
        (void)makeDiff("new.txt", working, staged);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    assert(thrown);
}

static void testMergeNonConflictingDifferentLines() {
    Snapshot base{{"a.txt", {"one", "two", "three"}}};
    Snapshot current{{"a.txt", {"ONE", "two", "three"}}};
    Snapshot target{{"a.txt", {"one", "TWO", "three"}}};

    FileMergeResult result = mergeSnapshots(base, current, target, "feature");
    assert(result.contentConflicts.empty());
    assert(result.snapshot.at("a.txt") == Lines({"ONE", "TWO", "three"}));
}

static void testMergeSameLineConflict() {
    Snapshot base{{"a.txt", {"before", "original", "after"}}};
    Snapshot current{{"a.txt", {"before", "current edit", "after"}}};
    Snapshot target{{"a.txt", {"before", "target edit", "after"}}};

    FileMergeResult result = mergeSnapshots(base, current, target, "feature");
    assert(result.contentConflicts.count("a.txt") == 1);

    const Lines& lines = result.snapshot.at("a.txt");
    assert(lines[1] == "<<<<<<< HEAD");
    assert(lines[2] == "current edit");
    assert(lines[3] == "=======");
    assert(lines[4] == "target edit");
    assert(lines[5] == ">>>>>>> feature");
}

static void testMergeFileAddedOnlyOnTarget() {
    Snapshot base;
    Snapshot current;
    Snapshot target{{"new.txt", {"new file"}}};

    FileMergeResult result = mergeSnapshots(base, current, target, "feature");
    assert(result.contentConflicts.empty());
    assert(result.snapshot.at("new.txt") == Lines({"new file"}));
}

static void testMergeModifyDeleteConflict() {
    Snapshot base{{"a.txt", {"original"}}};
    Snapshot current{{"a.txt", {"modified"}}};
    Snapshot target;

    FileMergeResult result = mergeSnapshots(base, current, target, "feature");
    assert(result.modifyDeleteConflicts.count("a.txt") == 1);
    assert(result.snapshot.at("a.txt") == Lines({"modified"}));
}

int main() {
    testDiffChangedAndAddedLines();
    testDiffNoChanges();
    testDiffUntrackedThrows();
    testMergeNonConflictingDifferentLines();
    testMergeSameLineConflict();
    testMergeFileAddedOnlyOnTarget();
    testMergeModifyDeleteConflict();

    std::cout << "All Git feature tests passed.\n";
    return 0;
}
