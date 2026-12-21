// Owner: Cherii
// One product (code/ID, name, price), input checks, and its CSV row format.
#pragma once
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <vector>
#include "Util.h"

struct Product {
    std::string code;  // the product ID, one word, example "A101"
    std::string name;  // example "Es Teh Manis" (may contain spaces)
    long price;        // whole number, example 15000
};

// Text that is safe inside the CSV file: not empty, no comma, semicolon or quote.
inline bool isSafeText(const char* text) {
    return text[0] != '\0' && strpbrk(text, ",;\"") == NULL;
}

// A product code is one word (no spaces), at most 20 characters.
inline bool isValidProductCode(const char* text) {
    if (!isSafeText(text) || strlen(text) > 20) return false;
    for (const char* p = text; *p != '\0'; p++)
        if (isspace((unsigned char)*p)) return false;
    return true;
}

// A product name may contain spaces, at most 30 characters.
inline bool isValidProductName(const char* text) {
    return isSafeText(text) && strlen(text) <= 30;
}

// "15000" -> 15000. Must be a whole number above 0, nothing else in the text.
inline bool parsePrice(const char* text, long& price) {
    long p;
    char extra;
    if (sscanf(text, "%ld %c", &p, &extra) != 1 || p <= 0) return false;
    price = p;
    return true;
}

// ---------- the data file: products.csv ----------
//   Code,Name,Price
//   A101,Es Teh Manis,5000
inline const char* productFileHeader() { return "Code,Name,Price"; }

inline std::string productToFileLine(const Product& p) {
    char number[32];
    sprintf(number, "%ld", p.price);
    return p.code + "," + p.name + "," + number;
}

// Reads one data row. Returns false if the row is not a valid product.
inline bool parseProductLine(const char* line, Product& product) {
    std::vector<std::string> f = splitFields(line);
    if (f.size() != 3) return false;
    long price;
    if (!isValidProductCode(f[0].c_str()) || !isValidProductName(f[1].c_str())) return false;
    if (!parsePrice(f[2].c_str(), price)) return false;
    product.code = f[0];
    product.name = f[1];
    product.price = price;
    return true;
}
