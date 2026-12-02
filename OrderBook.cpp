#include "OrderBook.h"
#include "CSVReader.h"

#include <map>
#include <algorithm>
#include <iostream>

// Changes - into / so the dates use the same format
static std::string normaliseDate(std::string date)
{
    for (char& c : date)
    {
        if (c == '-')
        {
            c = '/';
        }
    }

    return date;
}

// Reads the CSV file when the OrderBook is created
OrderBook::OrderBook(std::string filename)
{
    orders = CSVReader::readCSV(filename);
}

// Gets all the different products from the OrderBook
std::vector<std::string> OrderBook::getKnownProducts()
{
    std::vector<std::string> products;
    std::map<std::string, bool> prodMap;

    for (OrderBookEntry& e : orders)
    {
        prodMap[e.product] = true;
    }

    for (auto const& e : prodMap)
    {
        products.push_back(e.first);
    }

    return products;
}

// Gets the orders that match the type, product and timestamp
std::vector<OrderBookEntry> OrderBook::getOrders(
    OrderBookType type,
    std::string product,
    std::string timestamp
)
{
    std::vector<OrderBookEntry> orders_sub;

    for (OrderBookEntry& e : orders)
    {
        if (e.orderType == type &&
            e.product == product &&
            e.timestamp == timestamp)
        {
            orders_sub.push_back(e);
        }
    }

    return orders_sub;
}

// Gets the OHLC prices for the selected product and date range
std::vector<OHLCEntry> OrderBook::getOHLC(
    OrderBookType type,
    std::string product,
    std::string startDate,
    std::string endDate
)
{
    std::vector<OrderBookEntry> filteredOrders;

    startDate = normaliseDate(startDate);
    endDate = normaliseDate(endDate);

    for (OrderBookEntry& e : orders)
    {
        if (e.orderType != type)
        {
            continue;
        }

        if (e.product != product)
        {
            continue;
        }

        // Gets only the date part from the timestamp
        std::string date = e.timestamp.substr(0, 10);

        if (startDate != "" && date < startDate)
        {
            continue;
        }

        if (endDate != "" && date > endDate)
        {
            continue;
        }

        filteredOrders.push_back(e);
    }

    std::sort(
        filteredOrders.begin(),
        filteredOrders.end(),
        OrderBookEntry::compareByTimestamp
    );

    std::vector<OHLCEntry> ohlcEntries;

    for (OrderBookEntry& e : filteredOrders)
    {
        std::string date = e.timestamp.substr(0, 10);

        // Starts a new OHLC row if it is a new date
        if (ohlcEntries.empty() || ohlcEntries.back().date != date)
        {
            OHLCEntry newEntry{date, e.price};
            ohlcEntries.push_back(newEntry);
        }
        else
        {
            ohlcEntries.back().update(e.price);
        }
    }

    return ohlcEntries;
}

// Finds the highest price in the orders list
double OrderBook::getHighPrice(std::vector<OrderBookEntry>& orders)
{
    double max = orders[0].price;

    for (OrderBookEntry& e : orders)
    {
        if (e.price > max)
        {
            max = e.price;
        }
    }

    return max;
}

// Finds the lowest price in the orders list
double OrderBook::getLowPrice(std::vector<OrderBookEntry>& orders)
{
    double min = orders[0].price;

    for (OrderBookEntry& e : orders)
    {
        if (e.price < min)
        {
            min = e.price;
        }
    }

    return min;
}

// Gets the earliest timestamp in the OrderBook
std::string OrderBook::getEarliestTime()
{
    if (orders.empty())
    {
        return "";
    }

    return orders[0].timestamp;
}