// Owner: Theo
// Small helpers shared by the other files.
#pragma once
#include <stdio.h>
#include <ctype.h>
#include <string>
#include <vector>

// Lower-case copy of a text, for searching and sorting without caring about capitals.
inline std::string lowerText(std::string text) {
    for (size_t i = 0; i < text.size(); i++)
        text[i] = (char)tolower((unsigned char)text[i]);
    return text;
}

// Splits one CSV row into fields. Accepts "," and ";" as separators (Excel in
// some countries saves with ";") and removes the quotes around a field.
inline std::vector<std::string> splitFields(const char* line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
    for (const char* p = line; *p != '\0'; p++) {
        if (*p == '"') {
            inQuotes = !inQuotes;
        } else if ((*p == ',' || *p == ';') && !inQuotes) {
            fields.push_back(current);
            current.clear();
        } else if (*p != '\r' && *p != '\n') {
            current += *p;
        }
    }
    fields.push_back(current);
    return fields;
}

// Copies a file (used to keep a backup before unreadable rows are dropped).
inline void copyFile(const std::string& from, const std::string& to) {
    FILE* in = fopen(from.c_str(), "rb");
    if (in == NULL) return;
    FILE* out = fopen(to.c_str(), "wb");
    if (out != NULL) {
        char buffer[1024];
        size_t n;
        while ((n = fread(buffer, 1, sizeof(buffer), in)) > 0)
            fwrite(buffer, 1, n, out);
        fclose(out);
    }
    fclose(in);
}
