#pragma once

#include <string>
#include <vector>

#include "../Models/FileSystem.h"
#include "../Models/Repository.h"
#include "../Views/TerminalView.h"

using namespace std;

class CommandController {
private:
    FileSystem& fileSystem;
    Repository& repository;
    TerminalView& view;

    vector<string> tokenize(const string& command) const;

    string trim(const string& text) const;

    string resolveGitPath(const string& path) const;

    bool executeEcho(const string& command);

    void executeGit(const vector<string>& tokens);

public:
    CommandController(
        FileSystem& fileSystem,
        Repository& repository,
        TerminalView& view
    );

    void run();

    bool executeCommand(const string& command);
};
