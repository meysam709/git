#include "Repository.h"
#include <algorithm>
#include <sstream>

Repository::Repository(FileSystem& fileSystem) {
    this->fileSystem = &fileSystem;

    currentBranch = "";
    detachedHead = -1;
    nextCommitId = 1;

    initialized = false;
}

bool Repository::init() {
    if (initialized) {
        return false;
    }

    initialized = true;

    currentBranch = "main";
    detachedHead = -1;

    branches.push_back(Branch("main", -1));

    return true;
}

bool Repository::isInitialized() const {
    return initialized;
}

void Repository::setUsername(const string& username) {
    config.setUsername(username);
}

void Repository::setEmail(const string& email) {
    config.setEmail(email);
}

string Repository::getUsername() const {
    return config.getUsername();
}

string Repository::getEmail() const {
    return config.getEmail();
}

void Repository::createSnapshotRecursive(
    const Directory& directory,
    const string& path,
    Snapshot& snapshot
) const {
    for (const File& file : directory.getFiles()) {
        string filePath = path.empty()
            ? file.getName()
            : path + "/" + file.getName();

        snapshot.addFile(filePath, file.getContent());
    }

    for (const Directory& subDirectory : directory.getDirectories()) {
        string directoryPath = path.empty()
            ? subDirectory.getName()
            : path + "/" + subDirectory.getName();

        createSnapshotRecursive(
            subDirectory,
            directoryPath,
            snapshot
        );
    }
}

Snapshot Repository::createSnapshot() const {
    Snapshot snapshot;

    createSnapshotRecursive(
        fileSystem->getRoot(),
        "",
        snapshot
    );

    return snapshot;
}

int Repository::findBranchIndex(const string& name) const {
    for (size_t i = 0; i < branches.size(); i++) {
        if (branches[i].getName() == name) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

const Commit* Repository::findCommitById(int id) const {
    for (const Commit& c : commits) {
        if (c.getId() == id) {
            return &c;
        }
    }
    return nullptr;
}

int Repository::getHeadCommitId() const {
    if (!initialized) {
        return -1;
    }

    if (detachedHead != -1) {
        return detachedHead;
    }

    int idx = findBranchIndex(currentBranch);
    if (idx == -1) {
        return -1;
    }

    return branches[idx].getCommitId();
}

const Commit* Repository::getHeadCommit() const {
    int id = getHeadCommitId();
    if (id == -1) {
        return nullptr;
    }
    return findCommitById(id);
}

string Repository::normalizeFilePath(const string& path) const {
    string result = path;

    while (result.rfind("./", 0) == 0) {
        result.erase(0, 2);
    }

    while (!result.empty() && result[0] == '/') {
        result.erase(0, 1);
    }

    return result;
}

bool Repository::add(const string& path) {
    if (!initialized) {
        return false;
    }

    string filePath = normalizeFilePath(path);

    if (filePath.empty()) {
        return false;
    }

    Snapshot workingSnapshot = createSnapshot();

    if (workingSnapshot.hasFile(filePath)) {
        stagingArea.addFile(
            filePath,
            workingSnapshot.getFile(filePath)
        );
        return true;
    }

    const Commit* head = getHeadCommit();

    if (head != nullptr &&
        head->getSnapshot().hasFile(filePath)) {
        stagingArea.addDeletion(filePath);
        return true;
    }

    return false;
}

void Repository::addAll() {
    if (!initialized) {
        return;
    }

    Snapshot workingSnapshot = createSnapshot();

    for (const FileEntry& item : workingSnapshot.getFiles()) {
        stagingArea.addFile(item.path, item.content);
    }

    const Commit* head = getHeadCommit();

    if (head != nullptr) {
        for (const FileEntry& item : head->getSnapshot().getFiles()) {
            if (!workingSnapshot.hasFile(item.path)) {
                stagingArea.addDeletion(item.path);
            }
        }
    }
}

bool Repository::reset(const string& path) {
    if (!initialized) {
        return false;
    }

    string filePath = normalizeFilePath(path);

    if (!stagingArea.isStaged(filePath) && !stagingArea.isDeletionStaged(filePath)) {
        return false;
    }

    stagingArea.resetFile(filePath);
    return true;
}

void Repository::resetAll() {
    stagingArea.clear();
}

bool Repository::commit(const string& message) {
    if (!initialized || stagingArea.isEmpty()) {
        return false;
    }

    if (!config.isConfigured() || message.empty()) {
        return false;
    }

    int parentId = getHeadCommitId();

    Snapshot newSnapshot;

    const Commit* parent = getHeadCommit();

    if (parent != nullptr) {
        newSnapshot = parent->getSnapshot();
    }

    for (const FileEntry& item : stagingArea.getStagedFiles()) {
        newSnapshot.addFile(item.path, item.content);
    }

    for (const string& path : stagingArea.getStagedDeletions()) {
        newSnapshot.removeFile(path);
    }

    int id = nextCommitId++;

    Commit newCommit(
        id,
        parentId,
        -1,
        message,
        config.getUsername(),
        config.getEmail(),
        newSnapshot
    );

    commits.push_back(newCommit);

    if (detachedHead != -1) {
        detachedHead = id;
    } else {
        int idx = findBranchIndex(currentBranch);
        if (idx != -1) {
            branches[idx].setCommitId(id);
        }
    }

    stagingArea.clear();

    return true;
}

vector<string> Repository::status() const {
    vector<string> result;

    if (!initialized) {
        result.push_back("Repository not initialized.");
        return result;
    }

    if (detachedHead != -1) {
        result.push_back("HEAD detached at commit " +
                         to_string(detachedHead));
    } else {
        result.push_back("On branch " + currentBranch);
    }

    Snapshot workingSnapshot = createSnapshot();

    const Commit* head = getHeadCommit();

    Snapshot headSnapshot;

    if (head != nullptr) {
        headSnapshot = head->getSnapshot();
    }

    result.push_back("Staged files:");

    for (const FileEntry& item : stagingArea.getStagedFiles()) {
        result.push_back("  " + item.path);
    }

    for (const string& path : stagingArea.getStagedDeletions()) {
        result.push_back("  deleted: " + path);
    }

    result.push_back("Unstaged changes:");

    for (const FileEntry& item : workingSnapshot.getFiles()) {
        if (stagingArea.isStaged(item.path)) {
            continue;
        }

        if (!headSnapshot.hasFile(item.path)) {
            result.push_back("  untracked: " + item.path);
        } else if (headSnapshot.getFile(item.path) != item.content) {
            result.push_back("  modified: " + item.path);
        }
    }

    for (const FileEntry& item : headSnapshot.getFiles()) {
        if (!workingSnapshot.hasFile(item.path) &&
            !stagingArea.isDeletionStaged(item.path)) {
            result.push_back("  deleted: " + item.path);
        }
    }

    return result;
}

vector<Commit> Repository::log() const {
    vector<Commit> result;

    for (auto it = commits.rbegin(); it != commits.rend(); ++it) {
        result.push_back(*it);
    }

    return result;
}

bool Repository::createBranch(const string& name) {
    if (!initialized || name.empty()) {
        return false;
    }

    if (findBranchIndex(name) != -1) {
        return false;
    }

    branches.push_back(Branch(name, getHeadCommitId()));

    return true;
}

bool Repository::deleteBranch(const string& name) {
    if (!initialized || name == "main" || name == currentBranch) {
        return false;
    }

    int idx = findBranchIndex(name);
    if (idx == -1) {
        return false;
    }

    branches.erase(branches.begin() + idx);

    return true;
}

vector<string> Repository::getBranchNames() const {
    vector<string> result;

    for (const Branch& b : branches) {
        result.push_back(b.getName());
    }

    return result;
}

void Repository::restoreSnapshotToFileSystem(const Snapshot& snapshot) {
    fileSystem->clearWorkingTree();

    for (const FileEntry& entry : snapshot.getFiles()) {
        vector<string> parts;
        stringstream ss(entry.path);
        string part;
        while (getline(ss, part, '/')) {
            if (!part.empty()) {
                parts.push_back(part);
            }
        }

        string currentDir = "";
        for (size_t i = 0; i + 1 < parts.size(); i++) {
            currentDir += "/" + parts[i];
            fileSystem->mkdir(currentDir);
        }

        string fullFilePath = "/" + entry.path;
        fileSystem->touch(fullFilePath);
        if (!entry.content.empty()) {
            fileSystem->write(fullFilePath, entry.content[0]);
            for (size_t i = 1; i < entry.content.size(); i++) {
                fileSystem->append(fullFilePath, entry.content[i]);
            }
        }
    }
}

bool Repository::checkout(const string& target, string& outputMessage) {
    if (!initialized) {
        outputMessage = "Repository not initialized.";
        return false;
    }

    if (!stagingArea.isEmpty()) {
        outputMessage = "Cannot checkout with uncommitted staged changes.";
        return false;
    }
    int branchIdx = findBranchIndex(target);
    if (branchIdx != -1) {
        currentBranch = target;
        detachedHead = -1;
        int commitId = branches[branchIdx].getCommitId();
        if (commitId != -1) {
            const Commit* commit = findCommitById(commitId);
            if (commit != nullptr) {
                restoreSnapshotToFileSystem(commit->getSnapshot());
            }
        } else {
            fileSystem->clearWorkingTree();
        }
        outputMessage = "Switched to branch '" + target + "'.";
        return true;
    }


    bool isNumeric = !target.empty();
    for (char c : target) {
        if (!isdigit(static_cast<unsigned char>(c))) {
            isNumeric = false;
            break;
        }
    }

    if (isNumeric) {
        int commitId = stoi(target);
        const Commit* commit = findCommitById(commitId);
        if (commit != nullptr) {
            detachedHead = commitId;
            restoreSnapshotToFileSystem(commit->getSnapshot());
            outputMessage = "Note: switching to commit " + to_string(commitId) + " (detached HEAD).";
            return true;
        }
    }

    outputMessage = "Branch or commit '" + target + "' not found.";
    return false;
}

vector<string> Repository::diff() const {
    vector<string> result;

    if (!initialized) {
        result.push_back("Repository not initialized.");
        return result;
    }

    Snapshot workingSnapshot = createSnapshot();
    const Commit* head = getHeadCommit();
    Snapshot headSnapshot = (head != nullptr) ? head->getSnapshot() : Snapshot();

    for (const FileEntry& workFile : workingSnapshot.getFiles()) {
        if (!headSnapshot.hasFile(workFile.path)) {
            result.push_back("+++ new file: " + workFile.path);
            for (const string& line : workFile.content) {
                result.push_back("+ " + line);
            }
        } else {
            vector<string> headLines = headSnapshot.getFile(workFile.path);
            if (headLines != workFile.content) {
                result.push_back("--- a/" + workFile.path);
                result.push_back("+++ b/" + workFile.path);
                size_t maxLines = max(headLines.size(), workFile.content.size());
                for (size_t i = 0; i < maxLines; i++) {
                    if (i < headLines.size() && i < workFile.content.size()) {
                        if (headLines[i] != workFile.content[i]) {
                            result.push_back("- " + headLines[i]);
                            result.push_back("+ " + workFile.content[i]);
                        }
                    } else if (i < headLines.size()) {
                        result.push_back("- " + headLines[i]);
                    } else {
                        result.push_back("+ " + workFile.content[i]);
                    }
                }
            }
        }
    }

    for (const FileEntry& headFile : headSnapshot.getFiles()) {
        if (!workingSnapshot.hasFile(headFile.path)) {
            result.push_back("--- deleted file: " + headFile.path);
            for (const string& line : headFile.content) {
                result.push_back("- " + line);
            }
        }
    }

    if (result.empty()) {
        result.push_back("No differences.");
    }

    return result;
}

bool Repository::isAncestor(int ancestorId, int descendantId) const {
    if (ancestorId == -1 || descendantId == -1) {
        return false;
    }
    vector<int> stack;
    stack.push_back(descendantId);
    while (!stack.empty()) {
        int curr = stack.back();
        stack.pop_back();
        if (curr == ancestorId) {
            return true;
        }
        const Commit* c = findCommitById(curr);
        if (c != nullptr) {
            if (c->getParentId() != -1) {
                stack.push_back(c->getParentId());
            }
            if (c->getSecondParentId() != -1) {
                stack.push_back(c->getSecondParentId());
            }
        }
    }
    return false;
}

int Repository::findCommonAncestor(int commitId1, int commitId2) const {
    vector<int> ancestors1;
    vector<int> stack;
    if (commitId1 != -1) stack.push_back(commitId1);
    while (!stack.empty()) {
        int curr = stack.back();
        stack.pop_back();
        if (find(ancestors1.begin(), ancestors1.end(), curr) == ancestors1.end()) {
            ancestors1.push_back(curr);
            const Commit* c = findCommitById(curr);
            if (c != nullptr) {
                if (c->getParentId() != -1) stack.push_back(c->getParentId());
                if (c->getSecondParentId() != -1) stack.push_back(c->getSecondParentId());
            }
        }
    }

    int bestAncestor = -1;
    if (commitId2 != -1) stack.push_back(commitId2);
    while (!stack.empty()) {
        int curr = stack.back();
        stack.pop_back();
        if (find(ancestors1.begin(), ancestors1.end(), curr) != ancestors1.end()) {
            if (curr > bestAncestor) {
                bestAncestor = curr;
            }
        }
        const Commit* c = findCommitById(curr);
        if (c != nullptr) {
            if (c->getParentId() != -1) stack.push_back(c->getParentId());
            if (c->getSecondParentId() != -1) stack.push_back(c->getSecondParentId());
        }
    }
    return bestAncestor;
}

bool Repository::merge(const string& branchName, string& outputMessage) {
    if (!initialized) {
        outputMessage = "Repository not initialized.";
        return false;
    }

    if (detachedHead != -1) {
        outputMessage = "Cannot merge while in detached HEAD state.";
        return false;
    }

    if (!stagingArea.isEmpty()) {
        outputMessage = "Cannot merge with uncommitted staged changes.";
        return false;
    }

    int targetBranchIdx = findBranchIndex(branchName);
    if (targetBranchIdx == -1) {
        outputMessage = "Branch '" + branchName + "' not found.";
        return false;
    }

    if (branchName == currentBranch) {
        outputMessage = "Cannot merge a branch into itself.";
        return false;
    }

    int currentCommitId = getHeadCommitId();
    int targetCommitId = branches[targetBranchIdx].getCommitId();

    if (targetCommitId == -1 || targetCommitId == currentCommitId) {
        outputMessage = "Already up to date.";
        return true;
    }

    if (isAncestor(targetCommitId, currentCommitId)) {
        outputMessage = "Already up to date.";
        return true;
    }

    // Fast-forward merge
    if (currentCommitId == -1 || isAncestor(currentCommitId, targetCommitId)) {
        int currIdx = findBranchIndex(currentBranch);
        branches[currIdx].setCommitId(targetCommitId);
        const Commit* targetCommit = findCommitById(targetCommitId);
        if (targetCommit != nullptr) {
            restoreSnapshotToFileSystem(targetCommit->getSnapshot());
        }
        outputMessage = "Fast-forward merge with '" + branchName + "' completed.";
        return true;
    }

    // 3-way merge
    if (!config.isConfigured()) {
        outputMessage = "Configure user.name and user.email before creating a merge commit.";
        return false;
    }

    int baseCommitId = findCommonAncestor(currentCommitId, targetCommitId);
    Snapshot baseSnap = (baseCommitId != -1) ? findCommitById(baseCommitId)->getSnapshot() : Snapshot();
    Snapshot currSnap = findCommitById(currentCommitId)->getSnapshot();
    Snapshot targSnap = findCommitById(targetCommitId)->getSnapshot();

    vector<string> allPaths;
    for (const FileEntry& f : baseSnap.getFiles()) {
        if (find(allPaths.begin(), allPaths.end(), f.path) == allPaths.end()) allPaths.push_back(f.path);
    }
    for (const FileEntry& f : currSnap.getFiles()) {
        if (find(allPaths.begin(), allPaths.end(), f.path) == allPaths.end()) allPaths.push_back(f.path);
    }
    for (const FileEntry& f : targSnap.getFiles()) {
        if (find(allPaths.begin(), allPaths.end(), f.path) == allPaths.end()) allPaths.push_back(f.path);
    }

    Snapshot mergedSnap;
    bool hasConflicts = false;

    for (const string& path : allPaths) {
        bool inBase = baseSnap.hasFile(path);
        bool inCurr = currSnap.hasFile(path);
        bool inTarg = targSnap.hasFile(path);

        vector<string> baseContent = inBase ? baseSnap.getFile(path) : vector<string>{};
        vector<string> currContent = inCurr ? currSnap.getFile(path) : vector<string>{};
        vector<string> targContent = inTarg ? targSnap.getFile(path) : vector<string>{};

        if (inCurr && inTarg && currContent == targContent) {
            mergedSnap.addFile(path, currContent);
        } else if (!inCurr && !inTarg) {
            // Deleted in both
        } else if (inBase && inCurr && !inTarg && baseContent == currContent) {
            // Deleted in target, unchanged in current -> delete
        } else if (inBase && !inCurr && inTarg && baseContent == targContent) {
            // Deleted in current, unchanged in target -> delete
        } else if (inCurr && (!inBase || baseContent != currContent) && (!inTarg || (inBase && baseContent == targContent))) {
            // Modified or added only in current
            mergedSnap.addFile(path, currContent);
        } else if (inTarg && (!inBase || baseContent != targContent) && (!inCurr || (inBase && baseContent == currContent))) {
            // Modified or added only in target
            mergedSnap.addFile(path, targContent);
        } else {
            // Conflict: write conflict markers
            hasConflicts = true;
            vector<string> conflictContent;
            conflictContent.push_back("<<<<<<< " + currentBranch);
            for (const string& line : currContent) {
                conflictContent.push_back(line);
            }
            conflictContent.push_back("=======");
            for (const string& line : targContent) {
                conflictContent.push_back(line);
            }
            conflictContent.push_back(">>>>>>> " + branchName);
            mergedSnap.addFile(path, conflictContent);
        }
    }

    int id = nextCommitId++;
    Commit mergeCommit(
        id,
        currentCommitId,
        targetCommitId,
        "Merge branch '" + branchName + "' into " + currentBranch,
        config.getUsername(),
        config.getEmail(),
        mergedSnap
    );

    commits.push_back(mergeCommit);
    int currIdx = findBranchIndex(currentBranch);
    branches[currIdx].setCommitId(id);
    restoreSnapshotToFileSystem(mergedSnap);

    if (hasConflicts) {
        outputMessage = "Merge completed with conflicts (conflict markers added).";
    } else {
        outputMessage = "Merge branch '" + branchName + "' into '" + currentBranch + "' completed.";
    }
    return true;
}

string Repository::getCurrentBranch() const {
    if (detachedHead != -1) {
        return "HEAD detached";
    }

    return currentBranch;
}

int Repository::getHeadId() const {
    return getHeadCommitId();
}

const StagingArea& Repository::getStagingArea() const {
    return stagingArea;
}

const vector<Commit>& Repository::getCommits() const {
    return commits;
}

const vector<Branch>& Repository::getBranches() const {
    return branches;
}
