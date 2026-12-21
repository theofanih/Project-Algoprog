// Owner: Cherii
// One sale: its data, input parsing, dates/times, and the data-file (CSV) format.
#pragma once
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <string>
#include <vector>
#include "Util.h"

struct Sale {
    std::string buyerName;
    std::string itemCode;
    int amount;
    long price;             // price of ONE item when it was sold, 0 = unknown
    std::string date;       // YYYY-MM-DD, when the data was inputted
    std::string inputTime;  // HH:MM:SS, when the data was inputted
};

// ---------- date and time helpers ----------
inline std::string formatTime(time_t t, const char* format) {
    char buffer[32];
    strftime(buffer, sizeof(buffer), format, localtime(&t));
    return buffer;
}

inline std::string todayDate()   { return formatTime(time(NULL), "%Y-%m-%d"); }
inline std::string currentTime() { return formatTime(time(NULL), "%H:%M:%S"); }

// Date of N days ago as YYYY-MM-DD (text dates compare correctly with < and >=).
inline std::string dateDaysAgo(int days) {
    return formatTime(time(NULL) - (time_t)days * 24 * 60 * 60, "%Y-%m-%d");
}

// Checks the text looks like YYYY-MM-DD.
inline bool isValidDate(const char* text) {
    int y, m, d;
    if (strlen(text) != 10) return false;
    if (text[4] != '-' || text[7] != '-') return false;
    if (sscanf(text, "%4d-%2d-%2d", &y, &m, &d) != 3) return false;
    return m >= 1 && m <= 12 && d >= 1 && d <= 31;
}

// Checks the text looks like YYYY-MM (a month, example 2026-12).
inline bool isValidMonth(const char* text) {
    int y, m;
    if (strlen(text) != 7 || text[4] != '-') return false;
    for (int i = 0; i < 7; i++)
        if (i != 4 && !isdigit((unsigned char)text[i])) return false;
    if (sscanf(text, "%4d-%2d", &y, &m) != 2) return false;
    return m >= 1 && m <= 12;
}

// ---------- parsing the seller's input ----------
// "Budi A101 3" -> name, code, amount. Returns false if the format is wrong,
// the amount is not a positive whole number, or the name/code contain
// a comma, semicolon or quote (those would break the CSV file).
inline bool parseDetails(const char* line, std::string& name,
                         std::string& code, int& amount) {
    char n[64], c[64], extra[64];
    int a;
    if (sscanf(line, "%63s %63s %d %63s", n, c, &a, extra) != 3) return false;
    if (a <= 0) return false;
    if (strpbrk(n, ",;\"") != NULL || strpbrk(c, ",;\"") != NULL) return false;
    name = n;
    code = c;
    amount = a;
    return true;
}

// Same as parseDetails, and stamps the sale with today's date and the time now.
inline bool parseSale(const char* line, Sale& sale) {
    if (!parseDetails(line, sale.buyerName, sale.itemCode, sale.amount)) return false;
    sale.price = 0;  // the caller fills it in from the product list
    sale.date = todayDate();
    sale.inputTime = currentTime();
    return true;
}

// ---------- the data file: a CSV table that Excel opens directly ----------
// First row = column names, then one sale per row:
//   Buyer,Item,Amount,Price,Date,Time
//   Budi,A101,3,5000,2026-12-21,14:05:09
// Price = the price of ONE item at the moment of the sale. It stays in the file
// for good, so changing a product's price later does not change old sales.
// An empty Price means "unknown" (the item code was not in the product list).
// Older files without the Price column (Buyer,Item,Amount,Date,Time) can still be read.
inline const char* fileHeader() { return "Buyer,Item,Amount,Price,Date,Time"; }

inline std::string saleToFileLine(const Sale& s) {
    char amount[16], price[32];
    sprintf(amount, "%d", s.amount);
    price[0] = '\0';
    if (s.price > 0) sprintf(price, "%ld", s.price);
    return s.buyerName + "," + s.itemCode + "," + amount + "," + price + "," +
           s.date + "," + s.inputTime;
}

// Reads one data row (with the Price column, or the older format without it).
// *legacy is set to true when the row has no Price column.
// Returns false if the row is not a valid sale.
inline bool parseFileLine(const char* line, Sale& sale, bool* legacy = NULL) {
    std::vector<std::string> f = splitFields(line);
    if (f.size() != 5 && f.size() != 6) return false;
    bool old = (f.size() == 5);
    size_t d = old ? 3 : 4;  // position of the date column
    int a;
    char extra;
    if (sscanf(f[2].c_str(), "%d %c", &a, &extra) != 1 || a <= 0) return false;
    long price = 0;
    if (!old && !f[3].empty()) {
        if (sscanf(f[3].c_str(), "%ld %c", &price, &extra) != 1 || price < 0) return false;
    }
    if (f[0].empty() || f[1].empty() || f[d + 1].empty()) return false;
    if (!isValidDate(f[d].c_str())) return false;
    sale.buyerName = f[0];
    sale.itemCode = f[1];
    sale.amount = a;
    sale.price = price;
    sale.date = f[d];
    sale.inputTime = f[d + 1];
    if (legacy != NULL) *legacy = old;
    return true;
}
