// Owner: Azza
// Stores all sales in a vector (C++ array list) and prints them.
#pragma once
#include <iostream>
#include <vector>
#include "Sale.h"

class SalesList {
    std::vector<Sale> sales;

public:
    void add(const Sale& sale) { sales.push_back(sale); }

    size_t count() const { return sales.size(); }

    void printAll() const {
        if (sales.empty()) {
            std::cout << "No sales recorded yet.\n";
            return;
        }
        std::cout << "\n=== Sales Data ===\n";
        for (size_t i = 0; i < sales.size(); i++) {
            std::cout << (i + 1) << ". " << sales[i].name
                      << " - " << sales[i].itemCode << "\n";
        }
        std::cout << "Total sales: " << sales.size() << "\n";
    }
};
