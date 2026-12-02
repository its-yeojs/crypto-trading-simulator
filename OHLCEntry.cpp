#include "OHLCEntry.h"

OHLCEntry::OHLCEntry(std::string _date, double _price)
{
    date = _date;
    open = _price;
    high = _price;
    low = _price;
    close = _price;
}

// Updates the high, low, and close prices when a new price is added
void OHLCEntry::update(double price)
{
    if (price > high)
    {
        high = price;
    }

    if (price < low)
    {
        low = price;
    }

    close = price;
}