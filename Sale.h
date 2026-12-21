// Owner: Cherii
// Represents one sale and parses the "buyername itemcode amount" input format.
#pragma once
#include <stdio.h>
#include <time.h>
#include <string>

struct Sale {
    std::string buyerName;
    std::string itemCode;
    int amount;
    std::string time;  // when the data was inputted
};

// Returns the current date and time as "YYYY-MM-DD HH:MM:SS".
inline std::string currentTime() {
    char buffer[32];
    time_t now = time(NULL);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return buffer;
}

// Turns "Budi A101 3" into a Sale and stamps it with the current time.
// Returns false if the format is wrong or the amount is not a positive number.
inline bool parseSale(const char* line, Sale& sale) {
    char name[64], code[64], extra[64];
    int amount;
    int found = sscanf(line, "%63s %63s %d %63s", name, code, &amount, extra);
    if (found != 3) return false;   // too few or too many words, or amount not a number
    if (amount <= 0) return false;  // amount must be at least 1
    sale.buyerName = name;
    sale.itemCode = code;
    sale.amount = amount;
    sale.time = currentTime();
    return true;
}
