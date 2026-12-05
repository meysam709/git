#pragma once

#include <string>
#include <vector>

using namespace std;

class File {
private:
    string name;
    vector<string> content;

public:
    File(const string& name);

    string getName() const;

    void write(const string& text);
    void append(const string& text);
    void clear();

    vector<string> read() const;
    const vector<string>& getContent() const;
};