#pragma once

#include <string>
#include <vector>

/**
 * Data kamus dipisahkan dari struktur data dan dari UI.
 * Sumber utama: data/dictionary.csv (format 5 kolom dipisah '|').
 */
namespace DictionaryData {

struct Term {
    std::string id;
    std::string indonesian;
    std::string english;
    std::string category;
    std::string description;
};

// Mengembalikan false bila file tidak bisa dibaca atau tidak ada entri valid.
// `error` diisi pesan ringkas yang bisa ditampilkan di status UI.
bool loadFromFile(const std::string& path,
                  std::vector<Term>& outTerms,
                  std::string& error);

}  // namespace DictionaryData
