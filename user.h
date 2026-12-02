#pragma once

#include <string>

class User
{
public:
    User();

    // Creates a new user account
    bool registerUser();

    // Logs the user into the program
    bool loginUser();

    // Lets the user reset their password
    bool resetPassword();

    // Checks if the user is logged in
    bool isLoggedIn() const;

    // Gets the logged-in user's username
    std::string getUsername() const;

    // Gets the logged-in user's full name
    std::string getFullName() const;

    // Gets the logged-in user's email
    std::string getEmail() const;

private:
    std::string username;
    std::string fullName;
    std::string email;
    std::string passwordHash;
    bool loggedIn;

    // Converts the password into a hashed version
    std::string hashPassword(const std::string& password);

    // Checks if the user already exists using full name and email
    bool userExists(const std::string& fullNameInput, const std::string& emailInput);

    // Checks if the username already exists
    bool usernameExists(const std::string& usernameInput);

    // Creates a random username for the user
    std::string generateUsername();

    // Creates a wallet for a new user
    bool createWalletForUser(const std::string& usernameInput);
};