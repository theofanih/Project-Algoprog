// Owner: Azza
// Keeps all sales in a vector (C++ array list), saves/loads them from the
// data file, and can search, update, delete and print them.
#pragma once
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include "Sale.h"
#include "Util.h"
#include "ProductList.h"

// Decides which of two sales comes first when sorting.
// (A struct instead of a lambda, so the code also compiles with C++98.)
struct SaleCompare {
    const std::vector<Sale>* sales;
    int mode;

    SaleCompare(const std::vector<Sale>* s, int m) : sales(s), mode(m) {}

    bool operator()(size_t a, size_t b) const {
        const Sale& x = (*sales)[a];
        const Sale& y = (*sales)[b];
        switch (mode) {
            case 1:
                if (x.date != y.date) return x.date > y.date;
                return x.inputTime > y.inputTime;
            case 2:
                if (x.date != y.date) return x.date < y.date;
                return x.inputTime < y.inputTime;
            case 3: return lowerText(x.buyerName) < lowerText(y.buyerName);
            case 4: return lowerText(x.itemCode) < lowerText(y.itemCode);
            case 5: return x.amount > y.amount;
            default: return a < b;
        }
    }
};

// The totals of one month (used by SalesList::printMonthlyTotals).
struct MonthTotal {
    std::string month;  // "YYYY-MM"
    int sales;          // number of sales
    double items;       // sum of the amounts
    double money;       // sum of amount x price at the time of sale
};

inline bool monthTotalLess(const MonthTotal& a, const MonthTotal& b) {
    return a.month < b.month;
}

class SalesList {
    std::vector<Sale> sales;
    std::string filename;
    int skipped;  // rows of the file that could not be read
    int legacy;   // rows from an older file that had no Price column

public:
    SalesList(const std::string& file) : filename(file), skipped(0), legacy(0) {}

    // ----- file -----
    // Reads the CSV file. Rows that cannot be read are counted in skippedRows()
    // and a copy of the original file is kept as <file>.bak.
    void load() {
        FILE* f = fopen(filename.c_str(), "r");
        if (f == NULL) return;  // no file yet = no sales yet
        char line[1024];
        bool firstLine = true;
        while (fgets(line, sizeof(line), f) != NULL) {
            char* text = line;
            if (firstLine) {  // skip the invisible mark some programs add at the start
                if ((unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
                    (unsigned char)text[2] == 0xBF) text += 3;
                firstLine = false;
            }
            if (strspn(text, ",; \t\r\n") == strlen(text)) continue;  // empty row
            if (strncmp(text, "sep=", 4) == 0) continue;               // Excel hint row
            std::vector<std::string> fields = splitFields(text);
            if (fields.size() >= 5 && fields[0] == "Buyer" &&
                fields[1] == "Item" && fields[2] == "Amount") continue;  // column names
            Sale sale;
            bool legacyRow = false;
            if (parseFileLine(text, sale, &legacyRow)) {
                sales.push_back(sale);
                if (legacyRow) legacy++;
            } else {
                skipped++;
            }
        }
        fclose(f);
        if (skipped > 0 || legacy > 0) copyFile(filename, filename + ".bak");
    }

    int skippedRows() const { return skipped; }

    // Number of rows read from an older file that had no Price column.
    int legacyRows() const { return legacy; }

    bool save() const {
        FILE* f = fopen(filename.c_str(), "w");
        if (f == NULL) return false;  // for example: the file is open in Excel
        fprintf(f, "sep=,\n%s\n", fileHeader());
        for (size_t i = 0; i < sales.size(); i++)
            fprintf(f, "%s\n", saleToFileLine(sales[i]).c_str());
        fclose(f);
        return true;
    }

    // ----- change the data -----
    void add(const Sale& sale) { sales.push_back(sale); }

    bool remove(size_t index) {
        if (index >= sales.size()) return false;
        sales.erase(sales.begin() + index);
        return true;
    }

    const Sale& at(size_t index) const { return sales[index]; }

    // Changes buyer, item, amount and price. The date and time of input stay the same.
    bool update(size_t index, const std::string& name,
                const std::string& code, int amount, long price) {
        if (index >= sales.size()) return false;
        sales[index].buyerName = name;
        sales[index].itemCode = code;
        sales[index].amount = amount;
        sales[index].price = price;
        return true;
    }

    // Gives every sale that has no price the CURRENT price from the product list
    // (when its item code is in the list). Returns how many sales got a price.
    int fillMissingPrices(const ProductList& products) {
        int filled = 0;
        for (size_t i = 0; i < sales.size(); i++) {
            if (sales[i].price > 0) continue;
            int p = products.find(sales[i].itemCode);
            if (p < 0) continue;
            sales[i].price = products.at((size_t)p).price;
            filled++;
        }
        return filled;
    }

    int countWithoutPrice() const {
        int count = 0;
        for (size_t i = 0; i < sales.size(); i++)
            if (sales[i].price <= 0) count++;
        return count;
    }

    // ----- finding sales (these return positions in the list) -----
    std::vector<size_t> findAll() const {
        std::vector<size_t> found;
        for (size_t i = 0; i < sales.size(); i++) found.push_back(i);
        return found;
    }

    std::vector<size_t> findToday() const {
        std::vector<size_t> found;
        std::string today = todayDate();
        for (size_t i = 0; i < sales.size(); i++)
            if (sales[i].date == today) found.push_back(i);
        return found;
    }

    std::vector<size_t> findPastDays(int days) const {
        std::vector<size_t> found;
        std::string from = dateDaysAgo(days);
        std::string today = todayDate();
        for (size_t i = 0; i < sales.size(); i++)
            if (sales[i].date >= from && sales[i].date <= today) found.push_back(i);
        return found;
    }

    // Searches ALL saved sales. month is "YYYY-MM"; an empty month or item means "any".
    std::vector<size_t> search(const std::string& month, const std::string& item) const {
        std::vector<size_t> found;
        for (size_t i = 0; i < sales.size(); i++) {
            if (!month.empty() && sales[i].date.substr(0, month.size()) != month) continue;
            if (!item.empty() && lowerText(sales[i].itemCode) != lowerText(item)) continue;
            found.push_back(i);
        }
        return found;
    }

    // ----- sorting -----
    // Sorts a list of positions (not the data itself, so IDs stay correct).
    // mode: 0 = default (order of input), 1 = newest first, 2 = oldest first,
    //       3 = buyer A-Z, 4 = item code A-Z, 5 = largest amount first
    void sortPositions(std::vector<size_t>& positions, int mode) const {
        std::stable_sort(positions.begin(), positions.end(),
                         SaleCompare(&sales, mode));
    }

    // ----- totals -----
    // Prints a total for each month found in the given sales: how many sales,
    // how many items (sum of the amounts) and the total price (amount x the
    // price saved with each sale). A sale without a saved price is counted in
    // sales and items, but not in the total price.
    void printMonthlyTotals(const std::vector<size_t>& positions) const {
        if (positions.empty()) return;

        std::vector<MonthTotal> totals;
        int withoutPrice = 0;
        for (size_t k = 0; k < positions.size(); k++) {
            const Sale& s = sales[positions[k]];
            std::string month = s.date.substr(0, 7);

            size_t t = 0;
            while (t < totals.size() && totals[t].month != month) t++;
            if (t == totals.size()) {
                MonthTotal fresh;
                fresh.month = month;
                fresh.sales = 0;
                fresh.items = 0;
                fresh.money = 0;
                totals.push_back(fresh);
            }

            totals[t].sales++;
            totals[t].items += s.amount;
            if (s.price > 0) totals[t].money += (double)s.amount * (double)s.price;
            else withoutPrice++;
        }
        std::sort(totals.begin(), totals.end(), monthTotalLess);

        printf("\n=== Total per month ===\n");
        printf("%-10s %-7s %-12s %s\n", "Month", "Sales", "Items sold", "Total price");
        for (size_t t = 0; t < totals.size(); t++) {
            printf("%-10s %-7d %-12.0f %.0f\n", totals[t].month.c_str(),
                   totals[t].sales, totals[t].items, totals[t].money);
        }
        if (withoutPrice > 0) {
            printf("Note: %d sale(s) have no price (their item code was not in the product\n"
                   "list when sold), so they are not counted in Total price.\n"
                   "Add the product, then use Update on that entry to give it a price.\n",
                   withoutPrice);
        }
    }

    // ----- show -----
    void print(const std::vector<size_t>& positions) const {
        if (positions.empty()) {
            printf("  (no data)\n");
            return;
        }
        printf("%-4s %-15s %-10s %-7s %-9s %-11s %s\n",
               "ID", "Buyer", "Item", "Amount", "Price", "Date", "Time");
        for (size_t k = 0; k < positions.size(); k++) {
            const Sale& s = sales[positions[k]];
            char price[32];
            if (s.price > 0) sprintf(price, "%ld", s.price);
            else strcpy(price, "-");
            printf("%-4d %-15s %-10s %-7d %-9s %-11s %s\n", (int)positions[k] + 1,
                   s.buyerName.c_str(), s.itemCode.c_str(), s.amount, price,
                   s.date.c_str(), s.inputTime.c_str());
        }
        printf("Total: %d\n", (int)positions.size());
    }
};
