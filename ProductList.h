// Owner: Azza
// Keeps all products in a vector, saves/loads products.csv, and can add,
// update, delete and print them.
#pragma once
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "Product.h"
#include "Util.h"

class ProductList {
    std::vector<Product> products;
    std::string filename;
    int skipped;  // rows of the file that could not be read

public:
    ProductList(const std::string& file) : filename(file), skipped(0) {}

    // ----- file -----
    // Reads the CSV file. Rows that cannot be read (or repeat a code) are counted
    // in skippedRows() and a copy of the original file is kept as <file>.bak.
    void load() {
        FILE* f = fopen(filename.c_str(), "r");
        if (f == NULL) return;  // no file yet = no products yet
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
            if (fields.size() == 3 && fields[0] == "Code" &&
                fields[1] == "Name" && fields[2] == "Price") continue;  // column names
            Product product;
            if (parseProductLine(text, product) && find(product.code) < 0)
                products.push_back(product);
            else
                skipped++;
        }
        fclose(f);
        if (skipped > 0) copyFile(filename, filename + ".bak");
    }

    int skippedRows() const { return skipped; }

    bool save() const {
        FILE* f = fopen(filename.c_str(), "w");
        if (f == NULL) return false;  // for example: the file is open in Excel
        fprintf(f, "sep=,\n%s\n", productFileHeader());
        for (size_t i = 0; i < products.size(); i++)
            fprintf(f, "%s\n", productToFileLine(products[i]).c_str());
        fclose(f);
        return true;
    }

    // ----- find -----
    // Position of the product with this code (capitals do not matter), or -1.
    int find(const std::string& code) const {
        for (size_t i = 0; i < products.size(); i++)
            if (lowerText(products[i].code) == lowerText(code)) return (int)i;
        return -1;
    }

    const Product& at(size_t index) const { return products[index]; }

    // ----- change the data -----
    // Returns false if a product with this code already exists.
    bool add(const Product& product) {
        if (find(product.code) >= 0) return false;
        products.push_back(product);
        return true;
    }

    // The code is the product's ID, so only the name and price can change.
    bool update(size_t index, const std::string& name, long price) {
        if (index >= products.size()) return false;
        products[index].name = name;
        products[index].price = price;
        return true;
    }

    bool remove(size_t index) {
        if (index >= products.size()) return false;
        products.erase(products.begin() + index);
        return true;
    }

    // ----- show -----
    void print() const {
        if (products.empty()) {
            printf("  (no products yet)\n");
            return;
        }
        printf("%-12s %-30s %s\n", "Code", "Name", "Price");
        for (size_t i = 0; i < products.size(); i++)
            printf("%-12s %-30s %ld\n", products[i].code.c_str(),
                   products[i].name.c_str(), products[i].price);
        printf("Total: %d\n", (int)products.size());
    }
};
