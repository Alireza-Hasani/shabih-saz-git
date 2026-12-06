#pragma once

#include <map>
#include <string>
#include <vector>

#include "Commit.h"
#include "CommitHistory.h"
#include "GitConfig.h"
#include "RepositoryStatus.h"
#include "StagingArea.h"
#include "Types.h"

// Outcome of `git commit`.
struct CommitResult {
    enum class Status {
        Created,          // a new commit was made
        NothingToCommit,  // staging == last commit and the working tree is clean
        NoChangesAdded    // staging == last commit but there are Modified/Untracked files
    };

    Status status = Status::Created;
    int commitId = 0;
    std::string branchName;
    std::string message;

    bool isCreated() const { return status == Status::Created; }
    // "[main 1] first commit" / "nothing to commit, working tree clean" /
    // "no changes added to commit"
    std::string toString() const;
};

// What the command layer must do to the working directory after a checkout.
// Paths are root-relative. Apply `removed` first, then `written`
// (create missing sub-directories when writing). The Repository never touches
// directories itself; the command layer may delete directories that became empty.
struct WorkingTreeChanges {
    std::vector<std::string> removed;  // tracked files that do not exist in the target
    Snapshot written;                  // files to create or overwrite

    bool empty() const { return removed.empty() && written.empty(); }
};

// Outcome of `git checkout`.
struct CheckoutResult {
    enum class Kind {
        AlreadyOnBranch,   // nothing was changed
        SwitchedToBranch,  // HEAD now points to a branch
        DetachedHead       // HEAD now points directly to a commit
    };

    Kind kind = Kind::SwitchedToBranch;
    std::string branchName;     // for AlreadyOnBranch / SwitchedToBranch
    int commitId = 0;           // commit HEAD points to (0 = branch without commits)
    std::string commitMessage;  // message of that commit (empty if none)
    WorkingTreeChanges changes;

    // "Already on 'main'" / "Switched to branch 'feature'" / "HEAD is now at 2 <message>"
    std::string toString() const;
};

// One in-memory Git repository.
//
// The repository knows nothing about the file-system classes. Every command that
// needs the working directory receives it as a `Snapshot` ("working") that holds
// ALL files located under the repository root, keyed by ROOT-RELATIVE path
// (e.g. "src/main.cpp"). The command layer builds it from the workspace.
class Repository {
public:
    static constexpr const char* kDefaultBranch = "main";

    // `rootPath` is the absolute path of the directory where `git init` ran
    // (e.g. "/", "/project"). The default branch "main" is created with no commit.
    explicit Repository(std::string rootPath);

    // ---- location ----
    const std::string& getRootPath() const;
    bool contains(const std::string& absolutePath) const;  // path is the root or inside it
    // "/project/src/a.txt" -> "src/a.txt", "/project" -> "". Throws GitError if outside.
    std::string toRelativePath(const std::string& absolutePath) const;

    // ---- HEAD / branches (read-only access) ----
    bool isDetached() const;
    const std::string& getCurrentBranch() const;  // throws GitError when detached
    int getHeadCommitId() const;                  // 0 when there is no commit yet
    const Commit* getHeadCommit() const;          // nullptr when there is no commit yet
    const Snapshot& getHeadSnapshot() const;      // empty snapshot when there is no commit
    const std::map<std::string, int>& getBranches() const;  // name -> tip commit id (0 = none)

    const StagingArea& getStagingArea() const;
    const CommitHistory& getHistory() const;

    // ---- staging / commit ----
    // git add <FILE>: stages the file's working-tree state. If the file no longer
    // exists in the working tree but is staged, its deletion is staged.
    void add(const std::string& path, const Snapshot& working);

    // git add . : `dirPath` is the root-relative current directory ("" for the root).
    // Stages new, modified and deleted files of that directory and its subdirectories.
    void addAll(const std::string& dirPath, const Snapshot& working);

    // git reset <FILE>: staging entry goes back to the last commit's version
    // (or is removed if the file is not in the last commit).
    void reset(const std::string& path, const Snapshot& working);

    // git commit -m "<MESSAGE>". Throws in detached HEAD state.
    CommitResult commit(const std::string& message,
                        const GitConfig& config,
                        const Snapshot& working);

    // ---- status / log ----
    // git status (works in detached HEAD state too: "HEAD detached at <ID>")
    RepositoryStatus status(const Snapshot& working) const;

    // git log: commits reachable from HEAD, newest first. Throws if there is no commit.
    std::vector<const Commit*> log() const;
    // Text of `git log` (commits separated by an empty line, no trailing newline).
    std::string formatLog() const;

    // True if there are Staged or Modified (not staged) changes (Untracked files don't count).
    bool hasUncommittedChanges(const Snapshot& working) const;

    // ---- branches ----
    // Valid branch names are not empty, not made only of digits (they would be
    // confused with commit ids) and contain no whitespace.
    static bool isValidBranchName(const std::string& name);
    // True if the text is made only of digits, i.e. it denotes a commit id.
    static bool isCommitId(const std::string& text);

    bool branchExists(const std::string& name) const;

    // git branch <NAME>: new branch pointing to the commit HEAD points to.
    // Does not switch to it. Throws if there is no commit yet, the branch
    // already exists or the name is invalid.
    void createBranch(const std::string& name);

    // git branch -d <NAME>: throws if it does not exist or is the branch HEAD is on.
    void deleteBranch(const std::string& name);

    // git branch: one branch per line in alphabetical order, "* " marks the current one,
    // others are indented by two spaces (no trailing newline).
    std::string formatBranchList() const;

    // ---- checkout ----
    // git checkout <BRANCH_NAME | COMMIT_ID>: a text made only of digits is a commit id.
    CheckoutResult checkout(const std::string& target, const Snapshot& working);
    CheckoutResult checkoutBranch(const std::string& name, const Snapshot& working);
    // Moves to a commit: HEAD becomes detached.
    CheckoutResult checkoutCommit(int commitId, const Snapshot& working);

private:
    CommitResult createCommit(const std::string& message,
                              const GitConfig& config,
                              std::vector<int> parentIds);

    // Snapshot of a commit; the empty snapshot for id 0.
    const Snapshot& snapshotOf(int commitId) const;

    // Validates a switch of HEAD to `targetCommitId` (no uncommitted changes, no
    // untracked file would be overwritten) and computes the working-tree changes.
    // Does not modify the repository; throws GitError on failure.
    WorkingTreeChanges prepareSwitch(int targetCommitId, const Snapshot& working) const;

    std::string rootPath_;
    StagingArea staging_;
    CommitHistory history_;
    std::map<std::string, int> branches_;
    std::string currentBranch_;  // empty while HEAD is detached
    bool detached_ = false;
    int detachedCommitId_ = 0;
};
