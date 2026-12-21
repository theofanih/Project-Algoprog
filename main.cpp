// Owner: Theo
// Reads input from the seller until she types "done".
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "Sale.h"
#include "SalesList.h"

// Returns true if the line is "done" (any capitalization).
static bool isDone(const char* line) {
    const char* word = "done";
    size_t i = 0;
    for (; word[i] != '\0'; i++) {
        if (tolower((unsigned char)line[i]) != word[i]) return false;
    }
    return line[i] == '\0';
}

int main() {
    SalesList salesList;
    char line[256];

    printf("Enter sales as: buyername itemcode amount (example: Budi A101 3)\n");
    printf("Type 'done' to finish.\n");

    while (true) {
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == NULL) break;

        line[strcspn(line, "\r\n")] = '\0';  // remove newline

        if (isDone(line)) break;

        Sale sale;
        if (!parseSale(line, sale)) {
            printf("Invalid format. Use: buyername itemcode amount\n");
            continue;
        }
        salesList.add(sale);
    }

    salesList.printAll();
    return 0;
}
