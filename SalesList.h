// Owner: Azza
// Stores all sales in a vector (C++ array list) and prints them.
#pragma once
#include <stdio.h>
#include <vector>
#include "Sale.h"

class SalesList {
    std::vector<Sale> sales;

public:
    void add(const Sale& sale) { sales.push_back(sale); }

    size_t count() const { return sales.size(); }

    void printAll() const {
        if (sales.empty()) {
            printf("No sales recorded yet.\n");
            return;
        }
        printf("\n=== Sales Data ===\n");
        printf("%-4s %-15s %-10s %-7s %s\n",
               "No", "Buyer", "Item", "Amount", "Time");
        for (size_t i = 0; i < sales.size(); i++) {
            printf("%-4zu %-15s %-10s %-7d %s\n", i + 1,
                   sales[i].buyerName.c_str(), sales[i].itemCode.c_str(),
                   sales[i].amount, sales[i].time.c_str());
        }
        printf("Total sales: %zu\n", sales.size());
    }
};
