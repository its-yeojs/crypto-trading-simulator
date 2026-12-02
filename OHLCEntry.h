#pragma once

#include <string>

// Stores the open, high, low, and close prices for one date.
class OHLCEntry
{
public:
    OHLCEntry(std::string _date, double _price);

    void update(double price);

    std::string date;
    double open;
    double high;
    double low;
    double close;
};