#pragma once

#include <string>
#include <ctime>

#include "Snapshot.h"

using namespace std;

class Commit {
private:
    int id;
    int parentId;
    int secondParentId;

    string message;
    string author;
    string email;

    time_t timestamp;

    Snapshot snapshot;

public:
    Commit(
        int id = -1,
        int parentId = -1,
        int secondParentId = -1,
        const string& message = "",
        const string& author = "",
        const string& email = "",
        const Snapshot& snapshot = Snapshot()
    );

    int getId() const;
    int getParentId() const;
    int getSecondParentId() const;

    string getMessage() const;
    string getAuthor() const;
    string getEmail() const;

    time_t getTimestamp() const;

    const Snapshot& getSnapshot() const;
};
