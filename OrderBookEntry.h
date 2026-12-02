#pragma once

#include <string>

// Used to show whether the order is a bid, ask or unknown
enum class OrderBookType
{
    bid,
    ask,
    unknown
};

class OrderBookEntry
{
public:
    OrderBookEntry(
        double _price,
        double _amount,
        std::string _timestamp,
        std::string _product,
        OrderBookType _orderType
    );

    // Converts a string into an OrderBookType
    static OrderBookType stringToOrderBookType(std::string s);

    // Used to sort orders by timestamp
    static bool compareByTimestamp(OrderBookEntry& e1, OrderBookEntry& e2)
    {
        return e1.timestamp < e2.timestamp;
    }

    double price;
    double amount;
    std::string timestamp;
    std::string product;
    OrderBookType orderType;
};