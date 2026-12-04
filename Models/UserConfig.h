#pragma once

#include <string>

using namespace std;

class UserConfig {
private:
    string username;
    string email;

public:
    UserConfig();

    void setUsername(const string& username);
    void setEmail(const string& email);

    string getUsername() const;
    string getEmail() const;

    bool isConfigured() const;
};
