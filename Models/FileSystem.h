#pragma once

#include <string>
#include <vector>

#include "Directory.h"

using namespace std;

class FileSystem {
private:
    Directory root;
    string currentPath;

    vector<string> splitPath(const string& path) const;
    string normalizePath(const string& path) const;

    Directory* findDirectory(const string& path);
    const Directory* findDirectory(const string& path) const;

    File* findFile(const string& path);
    const File* findFile(const string& path) const;

    Directory* getParentDirectory(const string& path);
    string getFileName(const string& path) const;

public:
    FileSystem();

    string pwd() const;

    bool cd(const string& path);
    bool mkdir(const string& name);
    bool touch(const string& name);

    vector<string> ls() const;

    vector<string> cat(const string& path) const;

    bool write(const string& path, const string& text);
    bool append(const string& path, const string& text);

    bool rm(const string& path);

    void clearWorkingTree();

    Directory& getRoot();
    const Directory& getRoot() const;
};
