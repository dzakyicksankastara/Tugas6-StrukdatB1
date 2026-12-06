#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "DictionaryTypes.hpp"

/**
 * Antarmuka backend kamus.
 *
 * Aplikasi ini memakai HashDictionary (Hashmap sesuai materi
 * "9 Hashmap.pdf"). Antarmuka tetap dipisahkan agar UI tidak perlu tahu
 * detail struktur data di baliknya.
 */
class DictionaryEngine {
public:
    virtual ~DictionaryEngine() = default;

    virtual bool load(const std::string& path, std::string& message) = 0;

    virtual std::size_t size() const = 0;
    virtual LookupResult lookup(const std::string& query,
                                Direction direction) const = 0;

    // Saran autocomplete (key yang diawali prefix).
    virtual std::vector<std::string> suggestions(const std::string& prefix,
                                                 Direction direction,
                                                 std::size_t maxCount) const = 0;

    // Snapshot node Red-Black (disediakan untuk ekspansi visualizer).
    virtual std::vector<NodeView> treeNodes(Direction direction) const = 0;

    // Snapshot bucket untuk visualizer Hash Map.
    virtual std::vector<HashBucketView> bucketNodes(Direction direction) const = 0;

    virtual bool validate(std::string& reason) const = 0;

    virtual const char* backendName() const = 0;
    virtual bool isHashBackend() const = 0;
};
