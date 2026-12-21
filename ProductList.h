// Owner: Azza
// Keeps all products in a vector, saves/loads products.csv, and can add,
// update, delete and print them.
#pragma once
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "Product.h"
#include "Util.h"

class ProductList {
    std::vector<Product> products;
    std::string filename;
    int skipped;  // rows of the file that could not be read

public:
    explicit ProductList(const std::string& file) : filename(file), skipped(0) {}

    // ----- file -----
    // Reads the CSV file. Rows that cannot be read (or repeat a code) are counted
    // in skippedRows() and a copy of the original file is kept as <file>.bak.
    void load() {
        products.clear();
        skipped = 0;

        FILE* f = std::fopen(filename.c_str(), "r");
        if (f == NULL) return;  // no file yet = no products yet

        char line[1024];
        bool firstLine = true;
        while (std::fgets(line, sizeof(line), f) != NULL) {
            char* text = line;
            if (firstLine) {  // skip UTF-8 BOM if present
                unsigned char* u = (unsigned char*)text;
                if (u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF) text += 3;
                firstLine = false;
            }
            if (std::strspn(text, ",; \t\r\n") == std::strlen(text)) continue;  // empty row
            if (std::strncmp(text, "sep=", 4) == 0) continue;               // Excel hint row

            std::vector<std::string> fields = splitFields(text);
            if (fields.size() == 3 && fields[0] == "Code" &&
                fields[1] == "Name" && fields[2] == "Price") continue;  // column names

            Product product;
            if (parseProductLine(text, product) && find(product.code) < 0)
                products.push_back(product);
            else
                skipped++;
        }

        std::fclose(f);
        if (skipped > 0) copyFile(filename, filename + ".bak");
    }

    int skippedRows() const { return skipped; }

    bool save() const {
        FILE* f = std::fopen(filename.c_str(), "w");
        if (f == NULL) return false;  // for example: the file is open in Excel

        if (std::fprintf(f, "sep=,\n%s\n", productFileHeader()) < 0) {
            std::fclose(f);
            return false;
        }
        for (size_t i = 0; i < products.size(); i++) {
            if (std::fprintf(f, "%s\n", productToFileLine(products[i]).c_str()) < 0) {
                std::fclose(f);
                return false;
            }
        }
        bool ok = (std::ferror(f) == 0);
        if (std::fclose(f) != 0) ok = false;
        return ok;
    }

    // ----- find -----
    // Position of the product with this code (capitals do not matter), or -1.
    int find(const std::string& code) const {
        std::string target = lowerText(code);
        for (size_t i = 0; i < products.size(); i++)
            if (lowerText(products[i].code) == target) return (int)i;
        return -1;
    }

    const Product& at(size_t index) const { return products[index]; }

    // ----- change the data -----
    bool add(const Product& product) {
        if (find(product.code) >= 0) return false;
        products.push_back(product);
        return true;
    }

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
            std::printf("  (no products yet)\n");
            return;
        }
        std::printf("%-12s %-30s %s\n", "Code", "Name", "Price");
        for (size_t i = 0; i < products.size(); i++)
            std::printf("%-12s %-30s %ld\n", products[i].code.c_str(),
                        products[i].name.c_str(), products[i].price);
        std::printf("Total: %zu\n", products.size());
    }
};
