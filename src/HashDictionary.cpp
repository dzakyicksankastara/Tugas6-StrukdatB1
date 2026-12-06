#include "HashDictionary.hpp"

#include <algorithm>

#include "DictionaryData.hpp"
#include "TextUtil.hpp"

bool HashDictionary::load(const std::string& path, std::string& message) {
    std::vector<DictionaryData::Term> terms;
    std::string loadError;
    if (!DictionaryData::loadFromFile(path, terms, loadError)) {
        message = loadError;
        return false;
    }

    indonesianToEnglish_.clear();
    englishToIndonesian_.clear();

    std::size_t inserted = 0;
    for (std::size_t i = 0; i < terms.size(); ++i) {
        const DictionaryData::Term& term = terms[i];

        HashRecord idToEn;
        idToEn.key = term.indonesian;
        idToEn.translation = term.english;
        idToEn.description = term.description;
        idToEn.category = term.category;

        HashRecord enToId;
        enToId.key = term.english;
        enToId.translation = term.indonesian;
        enToId.description = term.description;
        enToId.category = term.category;

        const bool insertedIdToEn = indonesianToEnglish_.add(idToEn);
        const bool insertedEnToId = englishToIndonesian_.add(enToId);
        if (insertedIdToEn && insertedEnToId) {
            ++inserted;
        }
    }

    message = "Loaded " + std::to_string(inserted) + " term(s) from " + path +
              " into Hash Map";
    if (!loadError.empty()) {
        message += " (" + loadError + ")";
    }
    return inserted > 0;
}

std::size_t HashDictionary::size() const {
    return indonesianToEnglish_.size();
}

LookupResult HashDictionary::lookup(const std::string& query,
                                    Direction direction) const {
    LookupResult result;
    result.query = TextUtil::normalizeKey(query);

    if (result.query.empty()) {
        result.message = "EMPTY INPUT - type a word first.";
        return result;
    }

    const Hashmap& map = (direction == Direction::IndonesianToEnglish)
                             ? indonesianToEnglish_
                             : englishToIndonesian_;

    HashRecord record;
    if (!map.search(result.query, record)) {
        result.message = "NOT FOUND - no entry for '" + result.query + "'.";
        return result;
    }

    result.found = true;
    result.translation = record.translation;
    result.description = record.description;
    result.category = record.category;
    result.gimmick = record.gimmick;
    result.message = "FOUND - matched via Hash Map lookup (O(log n)).";
    return result;
}

std::vector<std::string> HashDictionary::suggestions(
    const std::string& prefix,
    Direction direction,
    std::size_t maxCount) const {
    std::vector<std::string> output;
    if (maxCount == 0) {
        return output;
    }

    const std::string normalizedPrefix = TextUtil::normalizeKey(prefix);
    const Hashmap& map = (direction == Direction::IndonesianToEnglish)
                             ? indonesianToEnglish_
                             : englishToIndonesian_;

    const std::vector<std::string> allKeys = map.keys();
    for (std::size_t i = 0; i < allKeys.size(); ++i) {
        if (TextUtil::startsWith(allKeys[i], normalizedPrefix)) {
            output.push_back(allKeys[i]);
        }
    }

    std::sort(output.begin(), output.end());
    if (output.size() > maxCount) {
        output.resize(maxCount);
    }
    return output;
}

std::vector<NodeView> HashDictionary::treeNodes(Direction direction) const {
    (void)direction;
    return std::vector<NodeView>();
}

std::vector<HashBucketView> HashDictionary::bucketNodes(
    Direction direction) const {
    const Hashmap& map = (direction == Direction::IndonesianToEnglish)
                             ? indonesianToEnglish_
                             : englishToIndonesian_;
    const std::vector<std::vector<std::string>> contents = map.bucketContents();

    std::vector<HashBucketView> output;
    output.reserve(contents.size());
    for (std::size_t i = 0; i < contents.size(); ++i) {
        HashBucketView bucket;
        bucket.index = i;
        bucket.keys = contents[i];
        output.push_back(bucket);
    }
    return output;
}

bool HashDictionary::validate(std::string& reason) const {
    if (!indonesianToEnglish_.validate(reason)) {
        reason = "ID->EN hash map: " + reason;
        return false;
    }
    if (!englishToIndonesian_.validate(reason)) {
        reason = "EN->ID hash map: " + reason;
        return false;
    }
    reason.clear();
    return true;
}
