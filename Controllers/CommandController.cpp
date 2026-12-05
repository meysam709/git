#include "CommandController.h"

#include <iostream>
#include <sstream>
#include <cctype>
#include <ctime>

using namespace std;

CommandController::CommandController(
    FileSystem& fileSystem,
    Repository& repository,
    TerminalView& view
)
    : fileSystem(fileSystem),
      repository(repository),
      view(view) {
}

string CommandController::trim(const string& text) const {
    size_t start = text.find_first_not_of(" \t\r\n");

    if (start == string::npos) {
        return "";
    }

    size_t end = text.find_last_not_of(" \t\r\n");

    return text.substr(start, end - start + 1);
}

vector<string> CommandController::tokenize(
    const string& command
) const {
    vector<string> tokens;

    string token;
    bool insideQuotes = false;
    char quoteType = '\0';
    bool tokenStarted = false;

    for (char c : command) {
        if (c == '"' || c == '\'') {
            if (!insideQuotes) {
                insideQuotes = true;
                quoteType = c;
                tokenStarted = true;
            }
            else if (c == quoteType) {
                insideQuotes = false;
            }
            else {
                token += c;
            }
        }
        else if (isspace(static_cast<unsigned char>(c)) &&
                 !insideQuotes) {

            if (tokenStarted) {
                tokens.push_back(token);
                token.clear();
                tokenStarted = false;
            }
        }
        else {
            token += c;
            tokenStarted = true;
        }
    }

    if (tokenStarted) {
        tokens.push_back(token);
    }

    return tokens;
}

string CommandController::resolveGitPath(
    const string& path
) const {
    string fullPath;

    if (!path.empty() && path[0] == '/') {
        fullPath = path;
    }
    else {
        fullPath = fileSystem.pwd() + "/" + path;
    }

    vector<string> parts;
    stringstream ss(fullPath);
    string part;

    while (getline(ss, part, '/')) {
        if (part.empty() || part == ".") {
            continue;
        }

        if (part == "..") {
            if (!parts.empty()) {
                parts.pop_back();
            }
        }
        else {
            parts.push_back(part);
        }
    }

    string result;

    for (size_t i = 0; i < parts.size(); i++) {
        if (i > 0) {
            result += "/";
        }

        result += parts[i];
    }

    return result;
}

bool CommandController::executeEcho(
    const string& command
) {
    bool insideQuotes = false;
    char quoteType = '\0';

    size_t redirectPosition = string::npos;
    bool appendMode = false;

    for (size_t i = 5; i < command.size(); i++) {
        char c = command[i];

        if (c == '"' || c == '\'') {
            if (!insideQuotes) {
                insideQuotes = true;
                quoteType = c;
            }
            else if (c == quoteType) {
                insideQuotes = false;
            }
        }

        if (c == '>' && !insideQuotes) {
            redirectPosition = i;

            if (i + 1 < command.size() &&
                command[i + 1] == '>') {
                appendMode = true;
            }

            break;
        }
    }

    if (redirectPosition == string::npos) {
        string text = trim(command.substr(5));

        view.showMessage(text);
        return true;
    }

    string text = trim(
        command.substr(5, redirectPosition - 5)
    );

    size_t pathStart = redirectPosition + (appendMode ? 2 : 1);

    string path = trim(command.substr(pathStart));

    if (text.size() >= 2 &&
        ((text.front() == '"' && text.back() == '"') ||
         (text.front() == '\'' && text.back() == '\''))) {

        text = text.substr(1, text.size() - 2);
    }

    if (path.size() >= 2 &&
        ((path.front() == '"' && path.back() == '"') ||
         (path.front() == '\'' && path.back() == '\''))) {

        path = path.substr(1, path.size() - 2);
    }

    if (path.empty()) {
        view.showError("File path is missing.");
        return true;
    }

    bool success = false;

    if (appendMode) {
        success = fileSystem.append(path, text);
    }
    else {
        success = fileSystem.write(path, text);
    }

    if (!success) {
        if (fileSystem.touch(path)) {
            if (appendMode) {
                success = fileSystem.append(path, text);
            }
            else {
                success = fileSystem.write(path, text);
            }
        }
    }

    if (success) {
        view.showMessage("File updated successfully.");
    }
    else {
        view.showError("Unable to write to file.");
    }

    return true;
}

void CommandController::executeGit(
    const vector<string>& tokens
) {
    if (tokens.size() < 2) {
        view.showError("Git command is missing.");
        return;
    }

    string command = tokens[1];


    if (command == "init") {
        if (repository.init()) {
            view.showMessage(
                "Initialized empty Git repository."
            );
        }
        else {
            view.showError("Repository already initialized.");
        }

        return;
    }

 
    if (command == "config") {
        if (tokens.size() < 4) {
            view.showError(
                "Usage: git config user.name <name>"
            );
            view.showError(
                "Usage: git config user.email <email>"
            );
            return;
        }

        if (tokens[2] == "user.name") {
            repository.setUsername(tokens[3]);

            view.showMessage("Username configured.");
        }
        else if (tokens[2] == "user.email") {
            repository.setEmail(tokens[3]);

            view.showMessage("Email configured.");
        }
        else {
            view.showError("Unknown config option.");
        }

        return;
    }


    if (!repository.isInitialized()) {
        view.showError("Repository not initialized.");
        return;
    }

  
    if (command == "add") {
        if (tokens.size() < 3) {
            view.showError("Usage: git add <path>");
            return;
        }

        if (tokens[2] == ".") {
            repository.addAll();

            view.showMessage("All changes staged.");
        }
        else {
            string path = resolveGitPath(tokens[2]);

            if (repository.add(path)) {
                view.showMessage("Changes staged.");
            }
            else {
                view.showError("Unable to stage this path.");
            }
        }

        return;
    }

 
    if (command == "reset") {
        if (tokens.size() < 3) {
            repository.resetAll();

            view.showMessage("Staging area cleared.");
            return;
        }

        string path = resolveGitPath(tokens[2]);

        if (repository.reset(path)) {
            view.showMessage("File unstaged.");
        }
        else {
            view.showError("File is not staged.");
        }

        return;
    }

  
    if (command == "commit") {
        if (tokens.size() < 4 || tokens[2] != "-m") {
            view.showError(
                "Usage: git commit -m \"message\""
            );
            return;
        }

        string message = tokens[3];

        for (size_t i = 4; i < tokens.size(); i++) {
            message += " " + tokens[i];
        }

        if (repository.commit(message)) {
            view.showMessage("Commit created successfully.");
        }
        else {
            view.showError(
                "Commit failed. Check config, message and staging area."
            );
        }

        return;
    }


    if (command == "status") {
        view.showLines(repository.status());
        return;
    }


    if (command == "log") {
        vector<Commit> commits = repository.log();

        if (commits.empty()) {
            view.showMessage("No commits yet.");
            return;
        }

        for (const Commit& commit : commits) {
            view.showMessage(
                "--------------------------------"
            );

            view.showMessage(
                "commit " + to_string(commit.getId())
            );

            if (commit.getSecondParentId() != -1) {
                view.showMessage(
                    "Merge: " + to_string(commit.getParentId()) +
                    " " + to_string(commit.getSecondParentId())
                );
            }

            view.showMessage(
                "Author: " + commit.getAuthor() +
                " <" + commit.getEmail() + ">"
            );

            time_t timestamp = commit.getTimestamp();

            string date = ctime(&timestamp);

            if (!date.empty() && date.back() == '\n') {
                date.pop_back();
            }

            view.showMessage("Date: " + date);

            view.showMessage(
                "    " + commit.getMessage()
            );
        }

        return;
    }


    if (command == "branch") {
        if (tokens.size() == 2) {
            vector<string> branches =
                repository.getBranchNames();

            string current = repository.getCurrentBranch();

            for (const string& branch : branches) {
                if (branch == current) {
                    view.showMessage("* " + branch);
                }
                else {
                    view.showMessage("  " + branch);
                }
            }
        }
        else if (tokens[2] == "-d") {
            if (tokens.size() < 4) {
                view.showError("Usage: git branch -d <name>");
                return;
            }
            if (repository.deleteBranch(tokens[3])) {
                view.showMessage("Branch deleted.");
            }
            else {
                view.showError("Unable to delete branch.");
            }
        }
        else {
            if (repository.createBranch(tokens[2])) {
                view.showMessage("Branch created.");
            }
            else {
                view.showError("Unable to create branch.");
            }
        }

        return;
    }


    if (command == "checkout") {
        if (tokens.size() < 3) {
            view.showError("Usage: git checkout <branch|commitId>");
            return;
        }

        string msg;
        if (repository.checkout(tokens[2], msg)) {
            view.showMessage(msg);
        }
        else {
            view.showError(msg);
        }

        return;
    }

    if (command == "diff") {
        view.showLines(repository.diff());
        return;
    }

    
    if (command == "merge") {
        if (tokens.size() < 3) {
            view.showError("Usage: git merge <branch>");
            return;
        }

        string msg;
        if (repository.merge(tokens[2], msg)) {
            view.showMessage(msg);
        }
        else {
            view.showError(msg);
        }

        return;
    }

    view.showError("Unknown Git command.");
}

bool CommandController::executeCommand(
    const string& command
) {
    string cleanedCommand = trim(command);

    if (cleanedCommand.empty()) {
        return true;
    }

    if (cleanedCommand == "exit") {
        view.showMessage("Goodbye.");
        return false;
    }

    if (cleanedCommand == "help") {
        view.showHelp();
        return true;
    }

    if (cleanedCommand.rfind("echo ", 0) == 0) {
        return executeEcho(cleanedCommand);
    }

    vector<string> tokens = tokenize(cleanedCommand);

    if (tokens.empty()) {
        return true;
    }

    string first = tokens[0];

    if (first == "git") {
        executeGit(tokens);
        return true;
    }


    if (first == "pwd") {
        view.showMessage(fileSystem.pwd());
        return true;
    }

    
    if (first == "ls") {
        view.showLines(fileSystem.ls());
        return true;
    }


    if (first == "cd") {
        if (tokens.size() < 2) {
            view.showError("Usage: cd <path>");
            return true;
        }

        if (fileSystem.cd(tokens[1])) {
            view.showMessage(fileSystem.pwd());
        }
        else {
            view.showError("Directory not found.");
        }

        return true;
    }


    if (first == "mkdir") {
        if (tokens.size() < 2) {
            view.showError("Usage: mkdir <name>");
            return true;
        }

        if (fileSystem.mkdir(tokens[1])) {
            view.showMessage("Directory created.");
        }
        else {
            view.showError("Unable to create directory.");
        }

        return true;
    }


    if (first == "touch") {
        if (tokens.size() < 2) {
            view.showError("Usage: touch <name>");
            return true;
        }

        if (fileSystem.touch(tokens[1])) {
            view.showMessage("File created.");
        }
        else {
            view.showError("Unable to create file.");
        }

        return true;
    }


    if (first == "cat") {
        if (tokens.size() < 2) {
            view.showError("Usage: cat <path>");
            return true;
        }

        view.showLines(fileSystem.cat(tokens[1]));
        return true;
    }


    if (first == "rm") {
        if (tokens.size() < 2) {
            view.showError("Usage: rm <path>");
            return true;
        }

        if (fileSystem.rm(tokens[1])) {
            view.showMessage("Removed successfully.");
        }
        else {
            view.showError("Unable to remove path.");
        }

        return true;
    }

    view.showError("Unknown command.");

    return true;
}

void CommandController::run() {
    view.showWelcome();

    string command;

    while (view.readCommand(command)) {
        if (!executeCommand(command)) {
            break;
        }
    }
}
