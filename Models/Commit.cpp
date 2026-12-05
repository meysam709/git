#include "Commit.h"

Commit::Commit(
    int id,
    int parentId,
    int secondParentId,
    const string& message,
    const string& author,
    const string& email,
    const Snapshot& snapshot
) {
    this->id = id;
    this->parentId = parentId;
    this->secondParentId = secondParentId;

    this->message = message;
    this->author = author;
    this->email = email;

    this->timestamp = time(nullptr);

    this->snapshot = snapshot;
}

int Commit::getId() const {
    return id;
}

int Commit::getParentId() const {
    return parentId;
}

int Commit::getSecondParentId() const {
    return secondParentId;
}

string Commit::getMessage() const {
    return message;
}

string Commit::getAuthor() const {
    return author;
}

string Commit::getEmail() const {
    return email;
}

time_t Commit::getTimestamp() const {
    return timestamp;
}

const Snapshot& Commit::getSnapshot() const {
    return snapshot;
}
