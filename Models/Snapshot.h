#pragma once

#include <string>
#include <vector>

using namespace std;

struct FileEntry {
    string path;
    vector<string> content;
};

class Snapshot {
private:
    vector<FileEntry> files;

    int findIndex(const string& path) const;

public:
    Snapshot();

    void addFile(const string& path, const vector<string>& content);
    void removeFile(const string& path);

    bool hasFile(const string& path) const;
    vector<string> getFile(const string& path) const;

    const vector<FileEntry>& getFiles() const;

    void clear();
    bool isEmpty() const;
    int getFileCount() const;
};
