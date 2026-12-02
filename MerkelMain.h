#pragma once

#include <string>

#include "OrderBook.h"
#include "user.h"

class MerkelMain
{
public:
    MerkelMain();

    void init();

private:
    void printLoginMenu();
    int getLoginOption();
    bool processLoginOption(int loginOption);

    void printMenu();
    int getUserOption();
    void processUserOption(int userOption);

    // Coursework features
    void ohlcAnalysis();
    void depositMoney();
    void withdrawMoney();
    void printWallet();
    void recentTrades();
    void tradingStatistics();
    void simulateTrades();

    // Wallet CSV helper functions
    double getUserBalance(const std::string& username);
    bool updateUserBalance(const std::string& username, double newBalance);

    // Trading CSV helper function
    void recordTrade(
        const std::string& timestamp,
        const std::string& product,
        const std::string& type,
        double price,
        double amount,
        const std::string& username
    );

private:
    std::string currentTime;

    OrderBook orderBook{"20200601.csv"};
    User currentUser;
};