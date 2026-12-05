#include "TerminalView.h"

bool TerminalView::readCommand(string& command) {
    cout << "M-Git> ";

    if (!getline(cin, command)) {
        return false;
    }

    return true;
}

void TerminalView::showWelcome() const {
    cout << "=================================\n";
    cout << "             M-Git \n";
    cout << "=================================\n";
}

void TerminalView::showHelp() const {
    cout << "\nAvailable Commands:\n\n";

    cout << "File System Commands:\n";
    cout << "  pwd\n";
    cout << "  ls\n";
    cout << "  cd <path>\n";
    cout << "  mkdir <name>\n";
    cout << "  touch <name>\n";
    cout << "  cat <path>\n";
    cout << "  rm <path>\n";
    cout << "  echo \"TEXT\" > <file>\n";
    cout << "  echo \"TEXT\" >> <file>\n\n";

    cout << "Git Commands:\n";
    cout << "  git init\n";
    cout << "  git config user.name <name>\n";
    cout << "  git config user.email <email>\n";
    cout << "  git add <path>\n";
    cout << "  git add .\n";
    cout << "  git reset <path>\n";
    cout << "  git commit -m \"message\"\n";
    cout << "  git status\n";
    cout << "  git log\n";
    cout << "  git branch\n";
    cout << "  git branch <name>\n";
    cout << "  git branch -d <name>\n";
    cout << "  git checkout <branch|commitId>\n";
    cout << "  git diff\n";
    cout << "  git merge <branch>\n\n";

    cout << "Other Commands:\n";
    cout << "  help\n";
    cout << "  exit\n\n";
}

void TerminalView::showMessage(const string& message) const {
    cout << message << '\n';
}

void TerminalView::showError(const string& error) const {
    cout << "Error: " << error << '\n';
}

void TerminalView::showLines(const vector<string>& lines) const {
    if (lines.empty()) {
        cout << "(empty)\n";
        return;
    }

    for (const string& line : lines) {
        cout << line << '\n';
    }
}
