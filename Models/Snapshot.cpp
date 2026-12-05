#include "Snapshot.h"

Snapshot::Snapshot() {
}

int Snapshot::findIndex(const string& path) const {
    for (size_t i = 0; i < files.size(); i++) {
        if (files[i].path == path) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Snapshot::addFile(
    const string& path,
    const vector<string>& content
) {
    int idx = findIndex(path);
    if (idx != -1) {
        files[idx].content = content;
    } else {
        FileEntry entry;
        entry.path = path;
        entry.content = content;
        files.push_back(entry);
    }
}

void Snapshot::removeFile(const string& path) {
    int idx = findIndex(path);
    if (idx != -1) {
        files.erase(files.begin() + idx);
    }
}

bool Snapshot::hasFile(const string& path) const {
    return findIndex(path) != -1;
}

vector<string> Snapshot::getFile(const string& path) const {
    int idx = findIndex(path);
    if (idx == -1) {
        return {};
    }
    return files[idx].content;
}

const vector<FileEntry>& Snapshot::getFiles() const {
    return files;
}

void Snapshot::clear() {
    files.clear();
}

bool Snapshot::isEmpty() const {
    return files.empty();
}

int Snapshot::getFileCount() const {
    return static_cast<int>(files.size());
}
