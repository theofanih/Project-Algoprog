// Owner: Cherii
// Represents one sale and parses the "name itemCode" input format.
#pragma once
#include <string>
#include <sstream>
#include <optional>

struct Sale {
    std::string name;
    std::string itemCode;
};

// Turns "Budi A101" into a Sale. Returns nothing if the format is wrong.
inline std::optional<Sale> parseSale(const std::string& line) {
    std::istringstream iss(line);
    Sale sale;
    std::string extra;
    if (!(iss >> sale.name >> sale.itemCode)) return std::nullopt;
    if (iss >> extra) return std::nullopt;  // more than 2 words
    return sale;
}
