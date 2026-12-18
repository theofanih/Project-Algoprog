// Owner: Theo
// Reads input from the seller until she types "done".
#include <iostream>
#include <string>
#include <algorithm>
#include <cctype>
#include "Sale.h"
#include "SalesList.h"

int main() {
    SalesList salesList;
    std::string line;

    std::cout << "Enter sales as: name itemCode (example: Budi A101)\n";
    std::cout << "Type 'done' to finish.\n";

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        std::string lower = line;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        if (lower == "done") break;

        auto sale = parseSale(line);
        if (!sale) {
            std::cout << "Invalid format. Use: name itemCode\n";
            continue;
        }
        salesList.add(*sale);
    }

    salesList.printAll();
    return 0;
}
