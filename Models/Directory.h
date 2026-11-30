#pragma once

#include <string>
#include <vector>

#include "File.h"

using namespace std;

class Directory {
private:
    string name;

    vector<File> files;
    vector<Directory> directories;

    bool isValidName(const string& name) const;

public:
    Directory(const string& name);

    string getName() const;

    bool createFile(const string& fileName);
    bool createDirectory(const string& dirName);

    File* findFile(const string& fileName);
    Directory* findDirectory(const string& dirName);

    bool removeFile(const string& fileName);
    bool removeDirectory(const string& dirName);

    vector<string> getFileNames() const;
    vector<string> getDirectoryNames() const;

    vector<File>& getFiles();
    const vector<File>& getFiles() const;

    vector<Directory>& getDirectories();
    const vector<Directory>& getDirectories() const;
};
