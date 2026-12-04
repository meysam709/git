#include "UserConfig.h"

UserConfig::UserConfig() {
    username = "";
    email = "";
}

void UserConfig::setUsername(const string& username) {
    this->username = username;
}

void UserConfig::setEmail(const string& email) {
    this->email = email;
}

string UserConfig::getUsername() const {
    return username;
}

string UserConfig::getEmail() const {
    return email;
}

bool UserConfig::isConfigured() const {
    return !username.empty() && !email.empty();
}
