#include "user.h"

#include <iostream>
#include <fstream>
#include <functional>
#include <random>
#include <cstdio>
#include <iomanip>
#include <vector>

#include "CSVReader.h"

static void removeCarriageReturn(std::string& text)
{
    if (!text.empty() && text.back() == '\r')
    {
        text.pop_back();
    }
}

// Sets the user details to empty when a User object is created
User::User()
{
    username = "";
    fullName = "";
    email = "";
    passwordHash = "";
    loggedIn = false;
}

// Converts the password into a hashed version before saving it
std::string User::hashPassword(const std::string& password)
{
    std::hash<std::string> hasher;
    return std::to_string(hasher(password));
}

// Checks if a user with the same full name and email already exists
bool User::userExists(const std::string& fullNameInput, const std::string& emailInput)
{
    std::ifstream file("USERS_REGISTER.CSV");

    if (!file.is_open())
    {
        return false;
    }

    std::string line;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 4)
        {
            continue;
        }

        std::string& storedFullName = tokens[1];
        std::string& storedEmail = tokens[2];

        if (storedFullName == fullNameInput && storedEmail == emailInput)
        {
            return true;
        }
    }

    return false;
}

// Checks if the generated username already exists
bool User::usernameExists(const std::string& usernameInput)
{
    std::ifstream file("USERS_REGISTER.CSV");

    if (!file.is_open())
    {
        return false;
    }

    std::string line;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 4)
        {
            continue;
        }

        if (tokens[0] == usernameInput)
        {
            return true;
        }
    }

    return false;
}

// Generates a random 10 digit username
std::string User::generateUsername()
{
    std::random_device rd;
    std::mt19937 generator(rd());

    std::uniform_int_distribution<long long> distribution(1000000000LL, 9999999999LL);

    std::string newUsername;

    do
    {
        newUsername = std::to_string(distribution(generator));
    }
    while (usernameExists(newUsername));

    return newUsername;
}

// Creates a wallet for a new user with the sign-up bonus
bool User::createWalletForUser(const std::string& usernameInput)
{
    const double signUpBonus = 1000.0;

    std::ofstream walletFile("USERS_WALLET.CSV", std::ios::app);

    if (!walletFile.is_open())
    {
        std::cout << "Error: Could not open USERS_WALLET.CSV." << std::endl;
        return false;
    }

    walletFile << std::fixed << std::setprecision(8)
               << usernameInput << "," << signUpBonus << std::endl;

    walletFile.close();

    return true;
}

// Registers a new user and saves the details into the register CSV file
bool User::registerUser()
{
    std::string password;

    std::cout << "\n=== Register New User ===" << std::endl;

    std::cout << "Enter full name: ";
    std::getline(std::cin, fullName);

    std::cout << "Enter email address: ";
    std::getline(std::cin, email);

    std::cout << "Enter password: ";
    std::getline(std::cin, password);

    if (fullName.empty() || email.empty() || password.empty())
    {
        std::cout << "Registration failed. Full name, email and password cannot be empty." << std::endl;
        return false;
    }

    if (userExists(fullName, email))
    {
        std::cout << "Registration failed. A user with this full name and email already exists." << std::endl;
        return false;
    }

    username = generateUsername();
    passwordHash = hashPassword(password);

    std::ofstream file("USERS_REGISTER.CSV", std::ios::app);

    if (!file.is_open())
    {
        std::cout << "Error: Could not open USERS_REGISTER.CSV." << std::endl;
        return false;
    }

    file << username << ","
         << fullName << ","
         << email << ","
         << passwordHash << std::endl;

    file.close();

    if (!createWalletForUser(username))
    {
        std::cout << "User was registered, but wallet creation failed." << std::endl;
        return false;
    }

    std::cout << "\nRegistration successful." << std::endl;
    std::cout << "Your generated username is: " << username << std::endl;
    std::cout << "This username will be used for your future logins." << std::endl;
    std::cout << "A sign-up bonus of 1000 has been added to your wallet." << std::endl;

    return true;
}

// Logs the user in by checking the username and password
bool User::loginUser()
{
    std::string usernameInput;
    std::string passwordInput;

    std::cout << "\n=== Login ===" << std::endl;

    std::cout << "Enter username: ";
    std::getline(std::cin, usernameInput);

    std::cout << "Enter password: ";
    std::getline(std::cin, passwordInput);

    if (usernameInput.empty() || passwordInput.empty())
    {
        std::cout << "Login failed. Username and password cannot be empty." << std::endl;
        return false;
    }

    std::ifstream file("USERS_REGISTER.CSV");

    if (!file.is_open())
    {
        std::cout << "No registered users found. Please register first." << std::endl;
        return false;
    }

    std::string line;
    std::string inputPasswordHash = hashPassword(passwordInput);

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 4)
        {
            continue;
        }

        std::string storedPasswordHash = tokens[3];
        removeCarriageReturn(storedPasswordHash);

        if (tokens[0] == usernameInput && storedPasswordHash == inputPasswordHash)
        {
            username = tokens[0];
            fullName = tokens[1];
            email = tokens[2];
            passwordHash = storedPasswordHash;
            loggedIn = true;

            std::cout << "Login successful. Welcome, " << fullName << "!" << std::endl;
            return true;
        }
    }

    std::cout << "Invalid username or password." << std::endl;

    return false;
}

// Resets the password if the username and email match
bool User::resetPassword()
{
    std::string usernameInput;
    std::string emailInput;
    std::string newPassword;

    std::cout << "\n=== Reset Password ===" << std::endl;

    std::cout << "Enter username: ";
    std::getline(std::cin, usernameInput);

    std::cout << "Enter email address: ";
    std::getline(std::cin, emailInput);

    if (usernameInput.empty() || emailInput.empty())
    {
        std::cout << "Password reset failed. Username and email cannot be empty." << std::endl;
        return false;
    }

    std::ifstream file("USERS_REGISTER.CSV");

    if (!file.is_open())
    {
        std::cout << "No registered users found." << std::endl;
        return false;
    }

    std::ofstream tempFile("TEMP_USERS_REGISTER.CSV");

    if (!tempFile.is_open())
    {
        std::cout << "Error: Could not create temporary file." << std::endl;
        return false;
    }

    std::string line;
    bool userFound = false;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 4)
        {
            continue;
        }

        std::string storedUsername = tokens[0];
        std::string storedFullName = tokens[1];
        std::string storedEmail = tokens[2];
        std::string storedPasswordHash = tokens[3];

        if (storedUsername == usernameInput && storedEmail == emailInput)
        {
            std::cout << "Enter new password: ";
            std::getline(std::cin, newPassword);

            if (newPassword.empty())
            {
                std::cout << "Password reset failed. New password cannot be empty." << std::endl;

                file.close();
                tempFile.close();

                remove("TEMP_USERS_REGISTER.CSV");

                return false;
            }

            storedPasswordHash = hashPassword(newPassword);
            userFound = true;
        }

        tempFile << storedUsername << ","
                 << storedFullName << ","
                 << storedEmail << ","
                 << storedPasswordHash << std::endl;
    }

    file.close();
    tempFile.close();

    if (userFound)
    {
        remove("USERS_REGISTER.CSV");
        rename("TEMP_USERS_REGISTER.CSV", "USERS_REGISTER.CSV");

        std::cout << "Password reset successful. You can now log in with your new password." << std::endl;
        return true;
    }
    else
    {
        remove("TEMP_USERS_REGISTER.CSV");

        std::cout << "Password reset failed. Username and email do not match." << std::endl;
        return false;
    }
}

// Checks if the user is logged in
bool User::isLoggedIn() const
{
    return loggedIn;
}

// Gets the current username
std::string User::getUsername() const
{
    return username;
}

// Gets the user's full name
std::string User::getFullName() const
{
    return fullName;
}

// Gets the user's email
std::string User::getEmail() const
{
    return email;
}