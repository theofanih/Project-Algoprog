// Owner: Theo
// Main menu and the screens: product list, list item sold, input sales.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <vector>
#include "Util.h"
#include "Sale.h"
#include "SalesList.h"
#include "Product.h"
#include "ProductList.h"

static const char* SALES_FILE = "sales.csv";        // opens in Excel
static const char* PRODUCT_FILE = "products.csv";   // opens in Excel
static const int PAST_DAYS = 30;                    // "past month"

// ---------- small helpers ----------
static void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Removes spaces and the newline at both ends of the text.
static void trim(char* s) {
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    size_t start = 0;
    while (s[start] != '\0' && isspace((unsigned char)s[start])) start++;
    if (start > 0) memmove(s, s + start, strlen(s + start) + 1);
}

// Reads one line from the keyboard. Returns false when the input has ended.
static bool readLine(char* buffer, int size) {
    if (fgets(buffer, size, stdin) == NULL) return false;
    trim(buffer);
    return true;
}

// Reads a menu number. 0 if the input ended, -1 if it is not a number.
static int readChoice() {
    char buffer[64];
    int choice;
    if (!readLine(buffer, sizeof(buffer))) return 0;
    if (sscanf(buffer, "%d", &choice) != 1) return -1;
    return choice;
}

// True if the text is "done" in any capitalization.
static bool isDone(const char* line) {
    const char* word = "done";
    size_t i = 0;
    for (; word[i] != '\0'; i++)
        if (tolower((unsigned char)line[i]) != word[i]) return false;
    return line[i] == '\0';
}

// Name of a sort mode, shown above the list.
static const char* sortName(int mode) {
    switch (mode) {
        case 1: return "newest first";
        case 2: return "oldest first";
        case 3: return "buyer A-Z";
        case 4: return "item code A-Z";
        case 5: return "largest amount first";
        default: return "order of input";
    }
}

// Asks for an ID and checks that it is one of the sales on screen.
static bool askId(const std::vector<size_t>& shown, const char* prompt, size_t& position) {
    char buffer[64];
    int id;
    printf("%s", prompt);
    if (!readLine(buffer, sizeof(buffer))) return false;
    if (sscanf(buffer, "%d", &id) != 1) return false;
    for (size_t k = 0; k < shown.size(); k++) {
        if ((int)shown[k] + 1 == id) {
            position = shown[k];
            return true;
        }
    }
    return false;
}

// ---------- 1. product list ----------
static void productMenu(ProductList& products) {
    std::string message;

    while (true) {
        clearScreen();
        printf("=== Product List ===\n");
        products.print();

        if (!message.empty()) printf("\n%s\n", message.c_str());
        message.clear();

        printf("\n1. Add a product\n");
        printf("2. Update a product\n");
        printf("3. Delete a product\n");
        printf("0. Back to main menu\n");
        printf("Choose: ");

        int choice = readChoice();

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            char code[256], name[256], priceText[256];
            long price;
            printf("Product code / ID (one word, empty = cancel): ");
            if (!readLine(code, sizeof(code))) return;
            if (code[0] == '\0') {
                message = "Add cancelled.";
                continue;
            }
            if (!isValidProductCode(code)) {
                message = "Invalid code. Use one word, max 20 characters, no commas or quotes.";
                continue;
            }
            if (products.find(code) >= 0) {
                message = "That product code already exists.";
                continue;
            }
            printf("Product name: ");
            if (!readLine(name, sizeof(name))) return;
            if (!isValidProductName(name)) {
                message = "Invalid name. Max 30 characters, no commas or quotes.";
                continue;
            }
            printf("Price (whole number, example 15000): ");
            if (!readLine(priceText, sizeof(priceText))) return;
            if (!parsePrice(priceText, price)) {
                message = "Invalid price. Use a whole number above 0, example: 15000";
                continue;
            }
            Product product;
            product.code = code;
            product.name = name;
            product.price = price;
            products.add(product);
            message = products.save() ? "Product added and saved to the file."
                                      : "Added, but could not write the file!";
        } else if (choice == 2) {
            char code[256], name[256], priceText[256];
            printf("Product code to update: ");
            if (!readLine(code, sizeof(code))) return;
            int index = products.find(code);
            if (index < 0) {
                message = "That product code is not in the list.";
                continue;
            }
            Product current = products.at((size_t)index);
            printf("New name (empty = keep \"%s\"): ", current.name.c_str());
            if (!readLine(name, sizeof(name))) return;
            printf("New price (empty = keep %ld): ", current.price);
            if (!readLine(priceText, sizeof(priceText))) return;

            std::string newName = current.name;
            long newPrice = current.price;
            if (name[0] != '\0') {
                if (!isValidProductName(name)) {
                    message = "Invalid name. Max 30 characters, no commas or quotes.";
                    continue;
                }
                newName = name;
            }
            if (priceText[0] != '\0') {
                if (!parsePrice(priceText, newPrice)) {
                    message = "Invalid price. Use a whole number above 0, example: 15000";
                    continue;
                }
            }
            products.update((size_t)index, newName, newPrice);
            message = products.save() ? "Product updated and saved to the file."
                                      : "Updated, but could not write the file!";
        } else if (choice == 3) {
            char code[256], answer[64];
            printf("Product code to delete: ");
            if (!readLine(code, sizeof(code))) return;
            int index = products.find(code);
            if (index < 0) {
                message = "That product code is not in the list.";
                continue;
            }
            printf("Delete %s - %s? (y/n): ", products.at((size_t)index).code.c_str(),
                   products.at((size_t)index).name.c_str());
            if (!readLine(answer, sizeof(answer))) return;
            if (tolower((unsigned char)answer[0]) == 'y') {
                products.remove((size_t)index);
                message = products.save() ? "Product deleted and the file is updated."
                                          : "Deleted, but could not write the file!";
            } else {
                message = "Delete cancelled.";
            }
        } else {
            message = "Please choose a number from the menu.";
        }
    }
}

// ---------- 2. list item sold ----------
static void listItemsSold(SalesList& list, const ProductList& products) {
    std::string monthFilter, itemFilter;
    bool searching = false;
    int sortMode = 0;
    bool showAll = false;  // false = past month, true = all saved data
    std::string message;

    while (true) {
        std::vector<size_t> shown;
        if (searching) shown = list.search(monthFilter, itemFilter);
        else if (showAll) shown = list.findAll();
        else shown = list.findPastDays(PAST_DAYS);
        list.sortPositions(shown, sortMode);

        clearScreen();
        if (searching) {
            printf("=== List Item Sold: search results (month: %s, item: %s) ===\n",
                   monthFilter.empty() ? "any" : monthFilter.c_str(),
                   itemFilter.empty() ? "any" : itemFilter.c_str());
        } else if (showAll) {
            printf("=== List Item Sold (all data) ===\n");
        } else {
            printf("=== List Item Sold (past %d days) ===\n", PAST_DAYS);
        }
        printf("Sorted by: %s\n", sortName(sortMode));
        list.print(shown);
        list.printMonthlyTotals(shown);

        if (!message.empty()) printf("\n%s\n", message.c_str());
        message.clear();

        printf("\n1. Search by month / item type\n");
        printf("2. %s\n", showAll ? "Show past month list" : "Show all list");
        printf("3. Update an entry\n");
        printf("4. Delete an entry\n");
        printf("5. Sort the list\n");
        printf("0. Back to main menu\n");
        printf("Choose: ");

        int choice = readChoice();

        if (choice == 0) {
            return;
        } else if (choice == 1) {
            char month[64], item[64];
            printf("Month (YYYY-MM, example 2026-12, empty = any): ");
            if (!readLine(month, sizeof(month))) return;
            printf("Item code (empty = any): ");
            if (!readLine(item, sizeof(item))) return;
            if (month[0] != '\0' && !isValidMonth(month)) {
                message = "Invalid month. Use YYYY-MM, example: 2026-12";
            } else {
                monthFilter = month;
                itemFilter = item;
                searching = (!monthFilter.empty() || !itemFilter.empty());
                if (!searching) message = "No search given, showing the list again.";
            }
        } else if (choice == 2) {
            searching = false;
            showAll = !showAll;
        } else if (choice == 3) {
            size_t position;
            if (!askId(shown, "ID to update: ", position)) {
                message = "That ID is not in the list on screen.";
                continue;
            }
            char line[256];
            printf("New data (buyername itemcode amount), empty = cancel: ");
            if (!readLine(line, sizeof(line))) return;
            if (line[0] == '\0') {
                message = "Update cancelled.";
                continue;
            }
            std::string name, code;
            int amount;
            if (!parseDetails(line, name, code, amount)) {
                message = "Invalid format. Use: buyername itemcode amount (no commas or quotes)";
            } else {
                // The saved price stays, unless the item changed or there was no price:
                // then the current price from the product list is saved.
                long price = list.at(position).price;
                if (price == 0 || lowerText(code) != lowerText(list.at(position).itemCode)) {
                    int p = products.find(code);
                    price = (p >= 0) ? products.at((size_t)p).price : 0;
                }
                list.update(position, name, code, amount, price);
                message = list.save() ? "Entry updated and saved to the file."
                                      : "Updated, but could not write the file!";
            }
        } else if (choice == 4) {
            size_t position;
            if (!askId(shown, "ID to delete: ", position)) {
                message = "That ID is not in the list on screen.";
                continue;
            }
            char answer[64];
            printf("Delete this entry? (y/n): ");
            if (!readLine(answer, sizeof(answer))) return;
            if (tolower((unsigned char)answer[0]) == 'y') {
                list.remove(position);
                message = list.save() ? "Entry deleted and the file is updated."
                                      : "Deleted, but could not write the file!";
            } else {
                message = "Delete cancelled.";
            }
        } else if (choice == 5) {
            printf("Sort by:\n");
            printf("1. Newest first    2. Oldest first\n");
            printf("3. Buyer A-Z       4. Item code A-Z\n");
            printf("5. Largest amount  0. Order of input\n");
            printf("Choose: ");
            int s = readChoice();
            if (s >= 0 && s <= 5) sortMode = s;
            else message = "Please choose a number from 0 to 5.";
        } else {
            message = "Please choose a number from the menu.";
        }
    }
}

// ---------- 3. input sales ----------
static void inputMode(SalesList& list, const ProductList& products) {
    std::string message;

    while (true) {
        clearScreen();
        printf("=== Input Sales ===\n");
        printf("Today's list (%s):\n", todayDate().c_str());
        list.print(list.findToday());

        if (!message.empty()) printf("\n%s\n", message.c_str());
        message.clear();

        printf("\nEnter: buyername itemcode amount (example: Budi A101 3)\n");
        printf("Type 'done' to go back to the main menu.\n> ");

        char line[256];
        if (!readLine(line, sizeof(line))) return;
        if (isDone(line)) return;

        Sale sale;
        if (!parseSale(line, sale)) {
            message = "Invalid format. Use: buyername itemcode amount (amount 1 or more, no commas or quotes)";
            continue;
        }
        // Save the price of this moment with the sale, so it never changes later.
        int p = products.find(sale.itemCode);
        sale.price = (p >= 0) ? products.at((size_t)p).price : 0;
        list.add(sale);
        if (!list.save())
            message = "Could not write the file! The data is only in memory.";
        else if (p >= 0)
            message = "Saved: " + sale.buyerName + " " + sale.itemCode;
        else
            message = "Saved: " + sale.buyerName + " " + sale.itemCode +
                      " (no price: this item code is not in the product list)";
    }
}

// ---------- start-up warning ----------
static void warnAboutSkippedRows(const char* file, int rows) {
    if (rows <= 0) return;
    printf("Warning: %d row(s) in %s could not be read.\n", rows, file);
    printf("A copy of the original file was saved as %s.bak\n", file);
    printf("Those rows are not loaded and are left out when %s is saved.\n\n", file);
}

// ---------- main menu ----------
int main() {
    ProductList products(PRODUCT_FILE);
    SalesList sales(SALES_FILE);
    products.load();
    sales.load();

    // A sales file from an older version has no Price column: add it once.
    bool converted = (sales.legacyRows() > 0);
    int pricesFilled = 0;
    bool convertedSaved = true;
    if (converted) {
        pricesFilled = sales.fillMissingPrices(products);
        convertedSaved = sales.save();
    }

    bool skippedAny = (products.skippedRows() > 0 || sales.skippedRows() > 0);
    if (skippedAny || converted) {
        warnAboutSkippedRows(PRODUCT_FILE, products.skippedRows());
        warnAboutSkippedRows(SALES_FILE, sales.skippedRows());
        if (converted) {
            printf("Notice: %s came from an older version and had no Price column.\n", SALES_FILE);
            printf("It now has one: %d sale(s) got the current product price and\n", pricesFilled);
            printf("%d sale(s) have no price (item code not in the product list).\n", sales.countWithoutPrice());
            printf("A copy of the old file was saved as %s.bak\n", SALES_FILE);
            if (!convertedSaved) printf("The new file could NOT be written. Close it in Excel and start again.\n");
            printf("\n");
        }
        if (skippedAny)
            printf("(Dates must look like 2026-12-21, prices must be whole numbers.)\n");
        printf("Press Enter to continue...");
        char wait[16];
        readLine(wait, sizeof(wait));
    }

    while (true) {
        clearScreen();
        printf("=== SALES TRACKER ===\n");
        printf("1. Product list\n");
        printf("2. List item sold\n");
        printf("3. Input sales\n");
        printf("0. Exit\n");
        printf("Choose: ");

        int choice = readChoice();
        if (choice == 1) productMenu(products);
        else if (choice == 2) listItemsSold(sales, products);
        else if (choice == 3) inputMode(sales, products);
        else if (choice == 0) break;
    }

    printf("Goodbye!\n");
    return 0;
}
