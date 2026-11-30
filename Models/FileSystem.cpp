#include "FileSystem.h"

#include <sstream>
#include <algorithm>

FileSystem::FileSystem() : root(""), currentPath("/") {
}

vector<string> FileSystem::splitPath(const string& path) const {
    vector<string> parts;
    string part;
    stringstream ss(path);

    while (getline(ss, part, '/')) {
        if (!part.empty()) {
            parts.push_back(part);
        }
    }

    return parts;
}

string FileSystem::normalizePath(const string& path) const {
    vector<string> parts = splitPath(
        (!path.empty() && path[0] == '/')
            ? path
            : currentPath + "/" + path
    );

    vector<string> normalized;

    for (const string& part : parts) {
        if (part == ".") {
            continue;
        }

        if (part == "..") {
            if (!normalized.empty()) {
                normalized.pop_back();
            }
        } else {
            normalized.push_back(part);
        }
    }

    string result = "/";

    for (size_t i = 0; i < normalized.size(); i++) {
        result += normalized[i];

        if (i + 1 < normalized.size()) {
            result += "/";
        }
    }

    return result;
}

Directory* FileSystem::findDirectory(const string& path) {
    string normalized = normalizePath(path);
    vector<string> parts = splitPath(normalized);

    Directory* current = &root;

    for (const string& part : parts) {
        current = current->findDirectory(part);

        if (current == nullptr) {
            return nullptr;
        }
    }

    return current;
}

const Directory* FileSystem::findDirectory(const string& path) const {
    string normalized = normalizePath(path);
    vector<string> parts = splitPath(normalized);

    const Directory* current = &root;

    for (const string& part : parts) {
        const Directory* next = nullptr;

        for (const Directory& directory : current->getDirectories()) {
            if (directory.getName() == part) {
                next = &directory;
                break;
            }
        }

        if (next == nullptr) {
            return nullptr;
        }

        current = next;
    }

    return current;
}

File* FileSystem::findFile(const string& path) {
    string normalized = normalizePath(path);

    size_t pos = normalized.find_last_of('/');

    string parentPath = normalized.substr(0, pos);
    string fileName = normalized.substr(pos + 1);

    Directory* parent = findDirectory(parentPath);

    if (parent == nullptr) {
        return nullptr;
    }

    return parent->findFile(fileName);
}

const File* FileSystem::findFile(const string& path) const {
    string normalized = normalizePath(path);

    size_t pos = normalized.find_last_of('/');

    string parentPath = normalized.substr(0, pos);
    string fileName = normalized.substr(pos + 1);

    const Directory* parent = findDirectory(parentPath);

    if (parent == nullptr) {
        return nullptr;
    }

    for (const File& file : parent->getFiles()) {
        if (file.getName() == fileName) {
            return &file;
        }
    }

    return nullptr;
}

Directory* FileSystem::getParentDirectory(const string& path) {
    string normalized = normalizePath(path);

    size_t pos = normalized.find_last_of('/');

    if (pos == 0) {
        return &root;
    }

    return findDirectory(normalized.substr(0, pos));
}

string FileSystem::getFileName(const string& path) const {
    string normalized = normalizePath(path);

    size_t pos = normalized.find_last_of('/');

    return normalized.substr(pos + 1);
}

string FileSystem::pwd() const {
    return currentPath;
}

bool FileSystem::cd(const string& path) {
    string target = normalizePath(path);

    if (findDirectory(target) == nullptr) {
        return false;
    }

    currentPath = target;
    return true;
}

bool FileSystem::mkdir(const string& name) {
    string target = normalizePath(name);

    if (target == "/") {
        return false;
    }

    Directory* parent = getParentDirectory(target);

    if (parent == nullptr) {
        return false;
    }

    return parent->createDirectory(getFileName(target));
}

bool FileSystem::touch(const string& name) {
    string target = normalizePath(name);

    if (target == "/") {
        return false;
    }

    Directory* parent = getParentDirectory(target);

    if (parent == nullptr) {
        return false;
    }

    return parent->createFile(getFileName(target));
}

vector<string> FileSystem::ls() const {
    vector<string> result;

    const Directory* current = findDirectory(currentPath);

    if (current == nullptr) {
        return result;
    }

    for (const string& name : current->getDirectoryNames()) {
        result.push_back(name + "/");
    }

    for (const string& name : current->getFileNames()) {
        result.push_back(name);
    }

    sort(result.begin(), result.end());

    return result;
}

vector<string> FileSystem::cat(const string& path) const {
    const File* file = findFile(path);

    if (file == nullptr) {
        return {};
    }

    return file->read();
}

bool FileSystem::write(const string& path, const string& text) {
    File* file = findFile(path);

    if (file == nullptr) {
        return false;
    }

    file->write(text);
    return true;
}

bool FileSystem::append(const string& path, const string& text) {
    File* file = findFile(path);

    if (file == nullptr) {
        return false;
    }

    file->append(text);
    return true;
}

bool FileSystem::rm(const string& path) {
    string target = normalizePath(path);

    if (target == "/") {
        return false;
    }

    Directory* parent = getParentDirectory(target);

    if (parent == nullptr) {
        return false;
    }

    string name = getFileName(target);

    if (parent->removeFile(name)) {
        return true;
    }

    return parent->removeDirectory(name);
}

void FileSystem::clearWorkingTree() {
    root.getFiles().clear();
    root.getDirectories().clear();
    currentPath = "/";
}

Directory& FileSystem::getRoot() {
    return root;
}

const Directory& FileSystem::getRoot() const {
    return root;
}
