#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "DictionaryEngine.hpp"
#include "HashMap.hpp"

/**
 * Kamus dwibahasa berbasis Hashmap.
 * Dua Hashmap dipakai: satu untuk ID->EN dan satu untuk EN->ID.
 *
 * Struktur Hashmap mengikuti materi "9 Hashmap.pdf": root Node dengan
 * key/value/left/right/parent/red serta operasi add/remove/rotasi.
 */
class HashDictionary : public DictionaryEngine {
public:
    HashDictionary() = default;
    ~HashDictionary() override = default;

    HashDictionary(const HashDictionary&) = delete;
    HashDictionary& operator=(const HashDictionary&) = delete;

    // Memuat data dari CSV lalu mengisi kedua Hashmap.
    bool load(const std::string& path, std::string& message) override;

    std::size_t size() const override;
    LookupResult lookup(const std::string& query,
                        Direction direction) const override;

    // Autocomplete: saran key yang diawali prefix, diurutkan alfabetis.
    std::vector<std::string> suggestions(const std::string& prefix,
                                         Direction direction,
                                         std::size_t maxCount) const override;

    // Hashmap tidak memakai visualizer tree terpisah.
    std::vector<NodeView> treeNodes(Direction direction) const override;

    // Snapshot bucket (dihitung dari isi Hashmap) untuk mempertahankan GUI.
    std::vector<HashBucketView> bucketNodes(Direction direction) const override;

    // Validasi kedua Hashmap sekaligus.
    bool validate(std::string& reason) const override;

    const char* backendName() const override { return "Hash Map"; }
    bool isHashBackend() const override { return true; }

private:
    Hashmap indonesianToEnglish_;
    Hashmap englishToIndonesian_;
};
