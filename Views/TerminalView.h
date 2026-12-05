#pragma once

#include <iostream>
#include <string>
#include <vector>

using namespace std;

class TerminalView {
public:
    bool readCommand(string& command);

    void showWelcome() const;
    void showHelp() const;

    void showMessage(const string& message) const;
    void showError(const string& error) const;

    void showLines(const vector<string>& lines) const;
};
