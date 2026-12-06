#include "DictionaryData.hpp"

#include <fstream>

#include "TextUtil.hpp"

namespace DictionaryData {
namespace {

// Parser manual: hanya std::string/std::vector, tidak memakai stringstream.
std::vector<std::string> splitFields(const std::string& line, char separator) {
    std::vector<std::string> fields;
    std::size_t start = 0;

    while (true) {
        const std::size_t found = line.find(separator, start);
        if (found == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, found - start));
        start = found + 1;
    }

    return fields;
}

}  // namespace

bool loadFromFile(const std::string& path,
                  std::vector<Term>& outTerms,
                  std::string& error) {
    outTerms.clear();
    error.clear();

    std::ifstream file(path.c_str());
    if (!file.is_open()) {
        error = "Cannot open dictionary file: " + path;
        return false;
    }

    int skippedLines = 0;
    std::string line;
    while (std::getline(file, line)) {
        const std::string trimmed = TextUtil::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }

        const std::vector<std::string> fields = splitFields(trimmed, '|');
        if (fields.size() < 5) {
            ++skippedLines;
            continue;
        }

        Term term;
        term.id = TextUtil::trim(fields[0]);
        term.indonesian = TextUtil::trim(fields[1]);
        term.english = TextUtil::trim(fields[2]);
        term.category = TextUtil::trim(fields[3]);
        term.description = TextUtil::trim(fields[4]);

        if (term.indonesian.empty() || term.english.empty()) {
            ++skippedLines;
            continue;
        }

        outTerms.push_back(term);
    }

    if (outTerms.empty()) {
        error = "No valid terms found in: " + path;
        return false;
    }

    if (skippedLines > 0) {
        error = "Loaded with " + std::to_string(skippedLines) +
                " skipped malformed line(s).";
    }
    return true;
}

}  // namespace DictionaryData
