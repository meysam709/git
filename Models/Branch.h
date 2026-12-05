#pragma once

#include <string>

using namespace std;

class Branch {
private:
    string name;
    int commitId;

public:
    Branch(const string& name = "", int commitId = -1);

    string getName() const;
    int getCommitId() const;

    void setCommitId(int commitId);
};
