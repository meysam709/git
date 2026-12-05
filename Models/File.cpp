#include "File.h"

File::File(const string& name) {
    this->name = name;
}

string File::getName() const {
    return name;
}

void File::write(const string& text) {
    content.clear();
    content.push_back(text);
}

void File::append(const string& text) {
    content.push_back(text);
}

void File::clear() {
    content.clear();
}

vector<string> File::read() const {
    return content;
}

const vector<string>& File::getContent() const {
    return content;
}