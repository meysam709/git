#include "Directory.h"

#include <cctype>
#include <algorithm>

Directory::Directory(const string& name) {
    this->name = name;
}

string Directory::getName() const {
    return name;
}

bool Directory::isValidName(const string& name) const {
    if (name.empty() || name == "." || name == "..") {
        return false;
    }

    for (char c : name) {
        if (!isalnum(static_cast<unsigned char>(c)) &&
            c != '_' && c != '-' && c != '.') {
            return false;
        }
    }

    return true;
}

bool Directory::createFile(const string& fileName) {
    if (!isValidName(fileName)) {
        return false;
    }

    if (findFile(fileName) != nullptr ||
        findDirectory(fileName) != nullptr) {
        return false;
    }

    files.emplace_back(fileName);
    return true;
}

bool Directory::createDirectory(const string& dirName) {
    if (!isValidName(dirName)) {
        return false;
    }

    if (findFile(dirName) != nullptr ||
        findDirectory(dirName) != nullptr) {
        return false;
    }

    directories.emplace_back(dirName);
    return true;
}

File* Directory::findFile(const string& fileName) {
    for (File& file : files) {
        if (file.getName() == fileName) {
            return &file;
        }
    }

    return nullptr;
}

Directory* Directory::findDirectory(const string& dirName) {
    for (Directory& directory : directories) {
        if (directory.getName() == dirName) {
            return &directory;
        }
    }

    return nullptr;
}

bool Directory::removeFile(const string& fileName) {
    auto it = find_if(
        files.begin(),
        files.end(),
        [&](const File& file) {
            return file.getName() == fileName;
        }
    );

    if (it == files.end()) {
        return false;
    }

    files.erase(it);
    return true;
}

bool Directory::removeDirectory(const string& dirName) {
    auto it = find_if(
        directories.begin(),
        directories.end(),
        [&](const Directory& directory) {
            return directory.getName() == dirName;
        }
    );

    if (it == directories.end()) {
        return false;
    }

    directories.erase(it);
    return true;
}

vector<string> Directory::getFileNames() const {
    vector<string> names;

    for (const File& file : files) {
        names.push_back(file.getName());
    }

    return names;
}

vector<string> Directory::getDirectoryNames() const {
    vector<string> names;

    for (const Directory& directory : directories) {
        names.push_back(directory.getName());
    }

    return names;
}

vector<File>& Directory::getFiles() {
    return files;
}

const vector<File>& Directory::getFiles() const {
    return files;
}

vector<Directory>& Directory::getDirectories() {
    return directories;
}

const vector<Directory>& Directory::getDirectories() const {
    return directories;
}
