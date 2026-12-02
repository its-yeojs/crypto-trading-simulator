#pragma once

#include "OrderBookEntry.h"
#include "CSVReader.h"
#include "OHLCEntry.h"

#include <string>
#include <vector>

class OrderBook
{
public:
    OrderBook(std::string filename);

    // Gets all the products in the order book
    std::vector<std::string> getKnownProducts();

    // Gets orders that match the type, product and timestamp
    std::vector<OrderBookEntry> getOrders(
        OrderBookType type,
        std::string product,
        std::string timestamp
    );

    // Gets OHLC data for a product within a date range
    std::vector<OHLCEntry> getOHLC(
        OrderBookType type,
        std::string product,
        std::string startDate,
        std::string endDate
    );

    // Gets the earliest timestamp in the order book
    std::string getEarliestTime();

    // Gets the highest price from a list of orders
    static double getHighPrice(std::vector<OrderBookEntry>& orders);

    // Gets the lowest price from a list of orders
    static double getLowPrice(std::vector<OrderBookEntry>& orders);

private:
    std::vector<OrderBookEntry> orders;
};