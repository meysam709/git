#include "StagingArea.h"

#include <algorithm>

StagingArea::StagingArea() {
}

int StagingArea::findFileIndex(const string& path) const {
    for (size_t i = 0; i < stagedFiles.size(); i++) {
        if (stagedFiles[i].path == path) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void StagingArea::addFile(
    const string& path,
    const vector<string>& content
) {
    int idx = findFileIndex(path);
    if (idx != -1) {
        stagedFiles[idx].content = content;
    } else {
        FileEntry entry;
        entry.path = path;
        entry.content = content;
        stagedFiles.push_back(entry);
    }

    stagedDeletions.erase(
        remove(
            stagedDeletions.begin(),
            stagedDeletions.end(),
            path
        ),
        stagedDeletions.end()
    );
}

void StagingArea::removeFile(const string& path) {
    int idx = findFileIndex(path);
    if (idx != -1) {
        stagedFiles.erase(stagedFiles.begin() + idx);
    }
}

void StagingArea::addDeletion(const string& path) {
    removeFile(path);

    if (!isDeletionStaged(path)) {
        stagedDeletions.push_back(path);
    }
}

bool StagingArea::isStaged(const string& path) const {
    return findFileIndex(path) != -1;
}

bool StagingArea::isDeletionStaged(const string& path) const {
    return find(stagedDeletions.begin(), stagedDeletions.end(), path) != stagedDeletions.end();
}

vector<string> StagingArea::getFile(const string& path) const {
    int idx = findFileIndex(path);
    if (idx == -1) {
        return {};
    }
    return stagedFiles[idx].content;
}

const vector<FileEntry>& StagingArea::getStagedFiles() const {
    return stagedFiles;
}

const vector<string>& StagingArea::getStagedDeletions() const {
    return stagedDeletions;
}

void StagingArea::resetFile(const string& path) {
    removeFile(path);

    stagedDeletions.erase(
        remove(
            stagedDeletions.begin(),
            stagedDeletions.end(),
            path
        ),
        stagedDeletions.end()
    );
}

void StagingArea::clear() {
    stagedFiles.clear();
    stagedDeletions.clear();
}

bool StagingArea::isEmpty() const {
    return stagedFiles.empty() && stagedDeletions.empty();
}

int StagingArea::getStagedCount() const {
    return static_cast<int>(
        stagedFiles.size() + stagedDeletions.size()
    );
}
