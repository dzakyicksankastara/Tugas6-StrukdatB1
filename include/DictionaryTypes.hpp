#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "EasterEgg.hpp"

// Arah terjemahan yang dipilih pengguna di UI.
enum class Direction {
    IndonesianToEnglish,
    EnglishToIndonesian
};

// Hasil pencarian siap ditampilkan UI; tidak mengandung pointer node mentah.
struct LookupResult {
    bool found = false;
    std::string query;
    std::string translation;
    std::string description;
    std::string category;
    EasterEgg* gimmick = nullptr;  // dicadangkan (antarmuka EasterEgg); saat ini selalu nullptr
    std::string message;
};

/**
 * Snapshot node untuk visualizer Red-Black Tree dan pengujian struktur.
 * Menyimpan hubungan antar-node tanpa membocorkan pointer internal.
 */
struct NodeView {
    std::string key;
    bool red = false;
    std::string parentKey;
    std::string leftKey;
    std::string rightKey;
    int depth = 0;
};

/**
 * Snapshot satu bucket Hash Map untuk visualizer.
 * `keys` adalah isi rantai (separate chaining) pada bucket tersebut.
 */
struct HashBucketView {
    std::size_t index = 0;
    std::vector<std::string> keys;
};
