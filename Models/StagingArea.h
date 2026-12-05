#pragma once

#include <string>
#include <vector>
#include "Snapshot.h"

using namespace std;

class StagingArea {
private:
    vector<FileEntry> stagedFiles;
    vector<string> stagedDeletions;

    int findFileIndex(const string& path) const;

public:
    StagingArea();

    void addFile(const string& path, const vector<string>& content);
    void removeFile(const string& path);

    void addDeletion(const string& path);

    bool isStaged(const string& path) const;
    bool isDeletionStaged(const string& path) const;

    vector<string> getFile(const string& path) const;

    const vector<FileEntry>& getStagedFiles() const;
    const vector<string>& getStagedDeletions() const;

    void resetFile(const string& path);

    void clear();

    bool isEmpty() const;

    int getStagedCount() const;
};
