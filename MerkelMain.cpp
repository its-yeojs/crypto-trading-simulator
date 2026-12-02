#include "MerkelMain.h"

#include <iostream>
#include <vector>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <iomanip>
#include <ctime>
#include <map>

#include "OrderBookEntry.h"
#include "CSVReader.h"
#include "OHLCEntry.h"

// Gets the current time for simulated trades
static std::string getSystemTimestamp()
{
    std::time_t now = std::time(nullptr);
    std::tm* timeInfo = std::localtime(&now);

    std::stringstream ss;
    ss << std::put_time(timeInfo, "%Y-%m-%d %H:%M:%S");

    return ss.str();
}

// Changes / to - so the date format matches
static std::string normaliseStatsDate(std::string date)
{
    for (char& c : date)
    {
        if (c == '/')
        {
            c = '-';
        }
    }

    return date;
}

// Removes trailing '\r' from a CSV field
static void removeCarriageReturn(std::string& text)
{
    if (!text.empty() && text.back() == '\r')
    {
        text.pop_back();
    }
}

// Prints the OHLC data in a table
static void printOHLCTable(std::string title, std::vector<OHLCEntry> entries)
{
    std::cout << "\n=== " << title << " ===" << std::endl;

    if (entries.empty())
    {
        std::cout << "No OHLC data found." << std::endl;
        return;
    }

    // 8 decimal places, since crypto amounts can be very small
    std::cout << std::left
              << std::setw(15) << "Date"
              << std::setw(15) << "Open"
              << std::setw(15) << "High"
              << std::setw(15) << "Low"
              << std::setw(15) << "Close"
              << std::endl;

    for (OHLCEntry& e : entries)
    {
        std::cout << std::left
                  << std::setw(15) << e.date
                  << std::setw(15) << e.open
                  << std::setw(15) << e.high
                  << std::setw(15) << e.low
                  << std::setw(15) << e.close
                  << std::endl;
    }

    std::cout << std::defaultfloat;
}

MerkelMain::MerkelMain()
{
}

// Starts with the login menu, then goes to the main menu
void MerkelMain::init()
{
    currentTime = orderBook.getEarliestTime();

    if (currentTime.empty())
    {
        std::cout << "Warning: no market data was loaded. Check that the market "
                  << "CSV file is in the same folder as the program." << std::endl;
    }

    bool loggedIn = false;

    while (!loggedIn)
    {
        printLoginMenu();
        int loginOption = getLoginOption();
        loggedIn = processLoginOption(loginOption);
    }

    int input;

    while (true)
    {
        printMenu();
        input = getUserOption();
        processUserOption(input);
    }
}

void MerkelMain::printLoginMenu()
{
    std::cout << "\n===== ACCOUNT MENU =====" << std::endl;
    std::cout << "1: Register" << std::endl;
    std::cout << "2: Login" << std::endl;
    std::cout << "3: Reset Password" << std::endl;
    std::cout << "0: Exit" << std::endl;
    std::cout << "========================" << std::endl;
}

int MerkelMain::getLoginOption()
{
    int loginOption = -1;
    std::string line;

    std::cout << "Type in 0-3" << std::endl;
    std::getline(std::cin, line);

    try
    {
        loginOption = std::stoi(line);
    }
    catch (const std::exception& e)
    {
        loginOption = -1;
    }

    std::cout << "You chose: " << loginOption << std::endl;

    return loginOption;
}

// Runs the option chosen from the login menu
bool MerkelMain::processLoginOption(int loginOption)
{
    switch (loginOption)
    {
    case 0:
        std::cout << "Exiting program." << std::endl;
        exit(0);
        break;

    case 1:
        currentUser.registerUser();
        return false;

    case 2:
        return currentUser.loginUser();

    case 3:
        currentUser.resetPassword();
        return false;

    default:
        std::cout << "Invalid choice. Choose 0-3." << std::endl;
        return false;
    }
}

void MerkelMain::printMenu()
{
    std::cout << "\n===== MAIN MENU =====" << std::endl;
    std::cout << "Logged in as: " << currentUser.getUsername() << std::endl;
    std::cout << "1: OHLC Analysis" << std::endl;
    std::cout << "2: Deposit Money" << std::endl;
    std::cout << "3: Withdraw Money" << std::endl;
    std::cout << "4: Print Wallet" << std::endl;
    std::cout << "5: Recent Trades" << std::endl;
    std::cout << "6: Trading Statistics" << std::endl;
    std::cout << "7: Simulate Trades" << std::endl;
    std::cout << "0: Exit" << std::endl;
    std::cout << "=====================" << std::endl;
}

void MerkelMain::printWallet()
{
    std::string username = currentUser.getUsername();
    double balance = getUserBalance(username);

    std::cout << "\n=== USER WALLET ===" << std::endl;
    std::cout << "Username: " << username << std::endl;
    std::cout << "Balance: " << balance << std::endl;
}

int MerkelMain::getUserOption()
{
    int userOption = -1;
    std::string line;

    std::cout << "Type in 0-7" << std::endl;
    std::getline(std::cin, line);

    try
    {
        userOption = std::stoi(line);
    }
    catch (const std::exception& e)
    {
        userOption = -1;
    }


    return userOption;
}

// Handles the selected main menu option
void MerkelMain::processUserOption(int userOption)
{
    switch (userOption)
    {
    case 0:
        std::cout << "Exiting program." << std::endl;
        exit(0);
        break;

    case 1:
        ohlcAnalysis();
        break;

    case 2:
        depositMoney();
        break;

    case 3:
        withdrawMoney();
        break;

    case 4:
        printWallet();
        break;

    case 5:
        recentTrades();
        break;

    case 6:
        tradingStatistics();
        break;

    case 7:
        simulateTrades();
        break;

    default:
        std::cout << "Invalid choice. Choose 0-7." << std::endl;
        break;
    }
}

// Shows ASK and BID OHLC tables for the selected product
void MerkelMain::ohlcAnalysis()
{
    std::string line;
    std::string filterChoice;
    std::string startDate = "";
    std::string endDate = "";

    std::vector<std::string> products = orderBook.getKnownProducts();

    if (products.empty())
    {
        std::cout << "No products found." << std::endl;
        return;
    }

    std::cout << "\n=== OHLC ANALYSIS ===" << std::endl;
    std::cout << "Available products:" << std::endl;

    for (size_t i = 0; i < products.size(); ++i)
    {
        std::cout << i + 1 << ": " << products[i] << std::endl;
    }

    std::cout << "Choose product number: ";
    std::getline(std::cin, line);

    int productChoice;

    try
    {
        productChoice = std::stoi(line);
    }
    catch (const std::exception& e)
    {
        std::cout << "Invalid input. Please enter a number." << std::endl;
        return;
    }

    if (productChoice < 1 || static_cast<size_t>(productChoice) > products.size())
    {
        std::cout << "Invalid product choice." << std::endl;
        return;
    }

    std::string product = products[productChoice - 1];

    std::cout << "Selected product: " << product << std::endl;

    std::cout << "Do you want to filter by date range? y/n: ";
    std::getline(std::cin, filterChoice);

    // Empty dates mean there is no date filter
    if (filterChoice == "y" || filterChoice == "Y")
    {
        std::cout << "Enter start date, e.g. 2020/06/01 or 2020-06-01: ";
        std::getline(std::cin, startDate);

        std::cout << "Enter end date, e.g. 2020/06/01 or 2020-06-01: ";
        std::getline(std::cin, endDate);
    }

    std::vector<OHLCEntry> askOHLC = orderBook.getOHLC(
        OrderBookType::ask,
        product,
        startDate,
        endDate
    );

    std::vector<OHLCEntry> bidOHLC = orderBook.getOHLC(
        OrderBookType::bid,
        product,
        startDate,
        endDate
    );

    printOHLCTable("ASK OHLC FOR " + product, askOHLC);
    printOHLCTable("BID OHLC FOR " + product, bidOHLC);
}

void MerkelMain::depositMoney()
{
    std::string line;
    double amount;

    std::cout << "\n=== Deposit Money ===" << std::endl;
    std::cout << "Enter amount to deposit: ";
    std::getline(std::cin, line);

    try
    {
        amount = std::stod(line);
    }
    catch (const std::exception& e)
    {
        std::cout << "Invalid amount. Please enter a number." << std::endl;
        return;
    }

    if (amount <= 0)
    {
        std::cout << "Deposit amount must be greater than 0." << std::endl;
        return;
    }

    std::string username = currentUser.getUsername();
    double currentBalance = getUserBalance(username);
    double newBalance = currentBalance + amount;

    if (updateUserBalance(username, newBalance))
    {
        std::cout << "Deposit successful." << std::endl;
        std::cout << "New balance: " << newBalance << std::endl;
    }
    else
    {
        std::cout << "Deposit failed. Could not update wallet." << std::endl;
    }
}

void MerkelMain::withdrawMoney()
{
    std::string line;
    double amount;

    std::cout << "\n=== Withdraw Money ===" << std::endl;
    std::cout << "Enter amount to withdraw: ";
    std::getline(std::cin, line);

    try
    {
        amount = std::stod(line);
    }
    catch (const std::exception& e)
    {
        std::cout << "Invalid amount. Please enter a number." << std::endl;
        return;
    }

    if (amount <= 0)
    {
        std::cout << "Withdrawal amount must be greater than 0." << std::endl;
        return;
    }

    std::string username = currentUser.getUsername();
    double currentBalance = getUserBalance(username);

    if (amount > currentBalance)
    {
        std::cout << "Withdrawal failed. Insufficient balance." << std::endl;
        std::cout << "Current balance: " << currentBalance << std::endl;
        return;
    }

    double newBalance = currentBalance - amount;

    if (updateUserBalance(username, newBalance))
    {
        std::cout << "Withdrawal successful." << std::endl;
        std::cout << "New balance: " << newBalance << std::endl;
    }
    else
    {
        std::cout << "Withdrawal failed. Could not update wallet." << std::endl;
    }
}

// Shows the user's last 5 trades.
void MerkelMain::recentTrades()
{
    std::ifstream file("USERS_TRADING.CSV");

    if (!file.is_open())
    {
        std::cout << "No trading records found." << std::endl;
        return;
    }

    std::string username = currentUser.getUsername();
    std::vector<std::string> userTrades;
    std::string line;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 6)
        {
            continue;
        }

        const std::string& timestamp = tokens[0];
        const std::string& product = tokens[1];
        const std::string& type = tokens[2];
        const std::string& price = tokens[3];
        const std::string& amount = tokens[4];

        std::string storedUsername = tokens[5];
        removeCarriageReturn(storedUsername);

        if (storedUsername == username)
        {
            userTrades.push_back(
                timestamp +
                " | " + type +
                " | Product: " + product +
                " | Price: " + price +
                " | Amount: " + amount
            );
        }
    }

    file.close();

    if (userTrades.empty())
    {
        std::cout << "No recent trades found for this user." << std::endl;
        return;
    }

    std::cout << "\n=== RECENT TRADES ===" << std::endl;

    // Only show the last 5
    int start = 0;

    if (userTrades.size() > 5)
    {
        start = userTrades.size() - 5;
    }

    for (size_t i = static_cast<size_t>(start); i < userTrades.size(); ++i)
    {
        std::cout << userTrades[i] << std::endl;
    }
}

// Shows trading stats with optional product or date filters
void MerkelMain::tradingStatistics()
{
    std::ifstream file("USERS_TRADING.CSV");

    if (!file.is_open())
    {
        std::cout << "No trading records found." << std::endl;
        return;
    }

    std::string username = currentUser.getUsername();
    std::string line;

    std::string choice;
    std::string productFilter = "";
    std::string filterChoice;
    std::string startDate = "";
    std::string endDate = "";

    std::cout << "\n=== TRADING STATISTICS OPTIONS ===" << std::endl;
    std::cout << "1: All products" << std::endl;
    std::cout << "2: Specific product" << std::endl;
    std::cout << "Choose option: ";
    std::getline(std::cin, choice);

    if (choice == "2")
    {
        std::vector<std::string> products = orderBook.getKnownProducts();

        std::cout << "\nAvailable products:" << std::endl;

        for (size_t i = 0; i < products.size(); ++i)
        {
            std::cout << i + 1 << ": " << products[i] << std::endl;
        }

        std::cout << "Choose product number: ";
        std::getline(std::cin, line);

        int productChoice;

        try
        {
            productChoice = std::stoi(line);
        }
        catch (const std::exception& e)
        {
            std::cout << "Invalid input. Please enter a number." << std::endl;
            file.close();
            return;
        }

        if (productChoice < 1 || static_cast<size_t>(productChoice) > products.size())
        {
            std::cout << "Invalid product choice." << std::endl;
            file.close();
            return;
        }

        productFilter = products[productChoice - 1];
        std::cout << "Selected product: " << productFilter << std::endl;
    }
    else if (choice != "1")
    {
        std::cout << "Invalid option. Please choose 1 or 2." << std::endl;
        file.close();
        return;
    }

    std::cout << "Do you want to filter by date range? y/n: ";
    std::getline(std::cin, filterChoice);

    if (filterChoice == "y" || filterChoice == "Y")
    {
        std::cout << "Enter start date, e.g. 2026-07-03 or 2026/07/03: ";
        std::getline(std::cin, startDate);

        std::cout << "Enter end date, e.g. 2026-07-03 or 2026/07/03: ";
        std::getline(std::cin, endDate);

        startDate = normaliseStatsDate(startDate);
        endDate = normaliseStatsDate(endDate);
    }

    int totalTrades = 0;
    int askTrades = 0;
    int bidTrades = 0;

    double totalAskValue = 0.0;
    double totalBidValue = 0.0;
    double totalAmount = 0.0;

    // Counts how many trades there are for each product
    std::map<std::string, int> productCount;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 6)
        {
            continue;
        }

        const std::string& timestamp = tokens[0];
        const std::string& product = tokens[1];
        const std::string& type = tokens[2];
        const std::string& priceString = tokens[3];
        const std::string& amountString = tokens[4];

        std::string storedUsername = tokens[5];
        removeCarriageReturn(storedUsername);

        if (storedUsername != username)
        {
            continue;
        }

        if (productFilter != "" && product != productFilter)
        {
            continue;
        }

        std::string tradeDate = timestamp.substr(0, 10);

        if (startDate != "" && tradeDate < startDate)
        {
            continue;
        }

        if (endDate != "" && tradeDate > endDate)
        {
            continue;
        }

        try
        {
            double price = std::stod(priceString);
            double amount = std::stod(amountString);
            double tradeValue = price * amount;

            totalTrades++;
            totalAmount += amount;
            productCount[product]++;

            if (type == "ASK")
            {
                askTrades++;
                totalAskValue += tradeValue;
            }
            else if (type == "BID")
            {
                bidTrades++;
                totalBidValue += tradeValue;
            }
        }
        catch (const std::exception& e)
        {
            std::cout << "Skipping invalid trade record." << std::endl;
        }
    }

    file.close();

    if (totalTrades == 0)
    {
        std::cout << "No trading statistics found for the selected filters." << std::endl;
        return;
    }

    double netWalletChange = totalAskValue - totalBidValue;

    std::cout << std::fixed << std::setprecision(8);

    std::cout << "\n=== TRADING STATISTICS ===" << std::endl;
    std::cout << "Username: " << username << std::endl;

    if (productFilter == "")
    {
        std::cout << "Product filter: All products" << std::endl;
    }
    else
    {
        std::cout << "Product filter: " << productFilter << std::endl;
    }

    if (startDate != "" && endDate != "")
    {
        std::cout << "Date range: " << startDate << " to " << endDate << std::endl;
    }
    else
    {
        std::cout << "Date range: All dates" << std::endl;
    }

    std::cout << "Total trades: " << totalTrades << std::endl;
    std::cout << "ASK trades: " << askTrades << std::endl;
    std::cout << "BID trades: " << bidTrades << std::endl;
    std::cout << "Total money received from ASK trades: " << totalAskValue << std::endl;
    std::cout << "Total money spent on BID trades: " << totalBidValue << std::endl;
    std::cout << "Net wallet change from trades: " << netWalletChange << std::endl;
    std::cout << "Total traded amount: " << totalAmount << std::endl;

    std::cout << "\nProduct breakdown:" << std::endl;

    for (auto const& item : productCount)
    {
        std::cout << item.first << ": " << item.second << " trades" << std::endl;
    }

    std::cout << std::defaultfloat;
}

// Creates 5 ASK and 5 BID fake trades for each product
void MerkelMain::simulateTrades()
{
    std::string username = currentUser.getUsername();
    double balance = getUserBalance(username);

    std::vector<std::string> products = orderBook.getKnownProducts();

    if (products.empty())
    {
        std::cout << "No products found. Simulation cannot run." << std::endl;
        return;
    }

    std::srand(std::time(nullptr));

    std::string timestamp = getSystemTimestamp();
    int tradesPerType = 5;
    int transactionCount = 0;

    std::cout << std::fixed << std::setprecision(8);

    std::cout << "\n=== SIMULATING TRADES ===" << std::endl;
    std::cout << "Timestamp used: " << timestamp << std::endl;

    for (std::string product : products)
    {
        std::vector<OrderBookEntry> entries = orderBook.getOrders(
            OrderBookType::ask,
            product,
            currentTime
        );

        // If there are no ASK orders, use BID orders instead
        if (entries.empty())
        {
            entries = orderBook.getOrders(
                OrderBookType::bid,
                product,
                currentTime
            );
        }

        if (entries.empty())
        {
            std::cout << "Skipping " << product
                      << " because no market data was found." << std::endl;
            continue;
        }

        // Uses the average of the highest and lowest price as the base price
        double basePrice = (OrderBook::getHighPrice(entries) + OrderBook::getLowPrice(entries)) / 2.0;

        for (int i = 1; i <= tradesPerType; ++i)
        {
            // Random amount between 0.01 and 0.10
            double amount = 0.01 + ((std::rand() % 10) / 100.0);

            // Picks a random margin from 1% to 5%
            double askMargin = 0.01 + ((std::rand() % 5) / 100.0);
            double bidMargin = 0.01 + ((std::rand() % 5) / 100.0);

            double askExtra = basePrice * askMargin;
            double askPrice = basePrice + askExtra;

            double bidDeduction = basePrice * bidMargin;
            double bidPrice = basePrice - bidDeduction;

            double askValue = askPrice * amount;
            balance += askValue;

            updateUserBalance(username, balance);
            recordTrade(timestamp, product, "ASK", askPrice, amount, username);
            transactionCount++;

            std::cout << "ASK | " << product
                      << " | Price: " << askPrice
                      << " | Amount: " << amount
                      << " | New balance: " << balance << std::endl;

            double bidValue = bidPrice * amount;

            // Only does the BID trade if there is enough balance
            if (balance >= bidValue)
            {
                balance -= bidValue;

                updateUserBalance(username, balance);
                recordTrade(timestamp, product, "BID", bidPrice, amount, username);
                transactionCount++;

                std::cout << "BID | " << product
                          << " | Price: " << bidPrice
                          << " | Amount: " << amount
                          << " | New balance: " << balance << std::endl;
            }
            else
            {
                std::cout << "BID skipped for " << product
                          << " because balance became insufficient." << std::endl;
            }
        }
    }

    std::cout << "\nSimulation complete." << std::endl;
    std::cout << "Total transactions created: " << transactionCount << std::endl;
    std::cout << "Final wallet balance: " << balance << std::endl;

    std::cout << std::defaultfloat;
}

// Gets the user's balance from the wallet CSV file
double MerkelMain::getUserBalance(const std::string& username)
{
    std::ifstream file("USERS_WALLET.CSV");

    if (!file.is_open())
    {
        std::cout << "Error: Could not open USERS_WALLET.CSV." << std::endl;
        return 0.0;
    }

    std::string line;

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 2)
        {
            continue;
        }

        if (tokens[0] == username)
        {
            try
            {
                return std::stod(tokens[1]);
            }
            catch (const std::exception& e)
            {
                std::cout << "Error: Invalid balance found in wallet file." << std::endl;
                return 0.0;
            }
        }
    }

    std::cout << "Wallet not found for this user." << std::endl;

    return 0.0;
}

// Updates the user's balance in the wallet CSV file
bool MerkelMain::updateUserBalance(const std::string& username, double newBalance)
{
    std::ifstream file("USERS_WALLET.CSV");

    if (!file.is_open())
    {
        std::cout << "Error: Could not open USERS_WALLET.CSV." << std::endl;
        return false;
    }

    std::ofstream tempFile("TEMP_USERS_WALLET.CSV");

    if (!tempFile.is_open())
    {
        std::cout << "Error: Could not create temporary wallet file." << std::endl;
        return false;
    }

    std::string line;
    bool userFound = false;

    // Saves the amount with 8 decimal places
    tempFile << std::fixed << std::setprecision(8);

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens = CSVReader::tokenise(line, ',');

        if (tokens.size() < 2)
        {
            continue;
        }

        std::string storedUsername = tokens[0];
        std::string storedBalance = tokens[1];

        if (storedUsername == username)
        {
            tempFile << storedUsername << "," << newBalance << std::endl;
            userFound = true;
        }
        else
        {
            tempFile << storedUsername << "," << storedBalance << std::endl;
        }
    }

    file.close();
    tempFile.close();

    if (!userFound)
    {
        remove("TEMP_USERS_WALLET.CSV");
        std::cout << "Wallet not found for this user." << std::endl;
        return false;
    }

    remove("USERS_WALLET.CSV");
    rename("TEMP_USERS_WALLET.CSV", "USERS_WALLET.CSV");

    return true;
}

void MerkelMain::recordTrade(
    const std::string& timestamp,
    const std::string& product,
    const std::string& type,
    double price,
    double amount,
    const std::string& username
)
{
    std::ofstream file("USERS_TRADING.CSV", std::ios::app);

    if (!file.is_open())
    {
        std::cout << "Error: Could not open USERS_TRADING.CSV." << std::endl;
        return;
    }

    // Saves the trade values with 8 decimal places
    file << std::fixed << std::setprecision(8)
         << timestamp << ","
         << product << ","
         << type << ","
         << price << ","
         << amount << ","
         << username << std::endl;

    file.close();
}