#pragma once

#include <string>

/**
 * Utilitas teks kecil untuk normalisasi kunci kamus.
 * Sengaja tidak memakai kontainer STL selain std::string sesuai aturan README.
 */
namespace TextUtil {

// Buang spasi di awal/akhir string.
std::string trim(const std::string& input);

// Kunci case-insensitive: trim -> huruf kecil ASCII -> spasi beruntun jadi satu.
// Contoh: "  Stack   OVERFLOW " -> "stack overflow".
std::string normalizeKey(const std::string& input);

// Cek prefix pada string yang sudah dinormalisasi (dipakai autocomplete).
bool startsWith(const std::string& text, const std::string& prefix);

}  // namespace TextUtil
