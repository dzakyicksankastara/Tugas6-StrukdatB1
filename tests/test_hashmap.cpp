#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "HashMap.hpp"
#include "HashDictionary.hpp"
#include "TextUtil.hpp"

namespace {

int failures = 0;

void check(bool condition, const char* message) {
    if (!condition) {
        ++failures;
        std::cout << "  [FAIL] " << message << std::endl;
    }
}

const NodeView* findView(const std::vector<NodeView>& views,
                         const std::string& key) {
    for (std::size_t i = 0; i < views.size(); ++i) {
        if (views[i].key == key) {
            return &views[i];
        }
    }
    return nullptr;
}

class CountingEgg : public EasterEgg {
public:
    void renderUI(SDL_Renderer*) override { ++calls; }
    int calls = 0;
};

void testBasicAddSearch() {
    std::cout << "[TEST] Hashmap add / duplicate / search" << std::endl;

    Hashmap map;
    std::string reason;
    check(map.size() == 0, "new Hashmap is empty");
    check(map.validate(reason), "empty Hashmap is valid");

    check(map.add("Compiler", "kompilator"), "first add succeeds");
    check(map.size() == 1, "size becomes 1");
    check(map.loadFactor() <= Hashmap::kMaxLoadFactor,
          "bucket snapshot load factor stays below threshold");
    check(map.validate(reason), "single-entry Hashmap is valid");

    std::string value;
    EasterEgg* gimmick = reinterpret_cast<EasterEgg*>(0x1);
    check(map.search("  COMPILER  ", value, gimmick),
          "case-insensitive search with spaces");
    check(value == "kompilator", "value is correct");
    check(gimmick == nullptr, "default gimmick is null");

    check(!map.add("compiler", "duplikat"), "duplicate add rejected");
    check(map.size() == 1, "duplicate does not change size");
    check(!map.search("missing", value, gimmick), "missing key rejected");
    check(map.validate(reason), "Hashmap valid after duplicate attempt");

    HashRecord record;
    record.key = "Stack Overflow";
    record.translation = "luapan tumpukan";
    record.description = "call stack melebihi kapasitas";
    record.category = "Memori";
    check(map.add(record), "full record add succeeds");
    HashRecord out;
    check(map.search("stack overflow", out), "full record search succeeds");
    check(out.description == record.description, "description stored");
    check(out.category == "Memori", "category stored");
}

void testSequentialAndReverseInsert() {
    std::cout << "[TEST] Hashmap sequential and reverse insertion" << std::endl;

    Hashmap ascending;
    Hashmap descending;
    std::string reason;

    for (int i = 0; i < 160; ++i) {
        std::string key = "k" + std::to_string(i);
        ascending.add(key, "nilai " + key);

        std::string reverseKey = "k" + std::to_string(159 - i);
        descending.add(reverseKey, "nilai " + reverseKey);

        if (!ascending.validate(reason)) {
            check(false, ("ascending invalid: " + reason).c_str());
            break;
        }
        if (!descending.validate(reason)) {
            check(false, ("descending invalid: " + reason).c_str());
            break;
        }
    }

    check(ascending.size() == 160, "ascending size = 160");
    check(descending.size() == 160, "descending size = 160");
    check(ascending.validate(reason), "ascending Hashmap valid");
    check(descending.validate(reason), "descending Hashmap valid");

    const std::vector<std::string> keys = ascending.inorderKeys();
    check(keys.size() == 160, "inorder traversal count");
    bool sorted = true;
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (!(keys[i - 1] < keys[i])) {
            sorted = false;
            break;
        }
    }
    check(sorted, "inorder keys are strictly sorted (BST property)");

    check(ascending.height() <= 16, "height stays logarithmic");
    check(descending.height() <= 16, "reverse height stays logarithmic");
}

void testRotationsAndRecoloring() {
    std::cout << "[TEST] Hashmap rotations and recoloring" << std::endl;
    std::string reason;

    Hashmap leftCase;
    leftCase.add("10", "a");
    leftCase.add("20", "b");
    leftCase.add("30", "c");
    const std::vector<NodeView> leftViews = leftCase.dumpNodes();
    const NodeView* leftRoot = findView(leftViews, "20");
    check(leftRoot != nullptr && leftRoot->depth == 0,
          "rotateToLeft raises key 20 to root");
    check(leftRoot != nullptr && leftRoot->leftKey == "10" &&
              leftRoot->rightKey == "30",
          "rotateToLeft keeps correct children");
    check(leftCase.validate(reason), "left-rotation Hashmap valid");

    Hashmap rightCase;
    rightCase.add("30", "a");
    rightCase.add("20", "b");
    rightCase.add("10", "c");
    const std::vector<NodeView> rightViews = rightCase.dumpNodes();
    const NodeView* rightRoot = findView(rightViews, "20");
    check(rightRoot != nullptr && rightRoot->depth == 0,
          "rotateToRight raises key 20 to root");
    check(rightRoot != nullptr && rightRoot->leftKey == "10" &&
              rightRoot->rightKey == "30",
          "rotateToRight keeps correct children");
    check(rightCase.validate(reason), "right-rotation Hashmap valid");

    Hashmap recolorCase;
    recolorCase.add("10", "a");
    recolorCase.add("5", "b");
    recolorCase.add("15", "c");
    recolorCase.add("2", "d");
    const std::vector<NodeView> colorViews = recolorCase.dumpNodes();
    const NodeView* rootView = findView(colorViews, "10");
    const NodeView* parentView = findView(colorViews, "5");
    const NodeView* uncleView = findView(colorViews, "15");
    check(rootView != nullptr && !rootView->red, "root recolored black");
    check(parentView != nullptr && !parentView->red,
          "parent recolored black after red-uncle case");
    check(uncleView != nullptr && !uncleView->red,
          "uncle recolored black after red-uncle case");
    check(recolorCase.validate(reason), "recoloring Hashmap valid");

    check(rightRoot != nullptr &&
              findView(rightViews, "10")->parentKey == "20",
          "left child parent pointer correct");
    check(rightRoot != nullptr &&
              findView(rightViews, "30")->parentKey == "20",
          "right child parent pointer correct");
}

void testRemove() {
    std::cout << "[TEST] Hashmap remove and Red-Black delete fix-up" << std::endl;

    std::string reason;

    // Hapus leaf, node dengan satu anak, dan node dengan dua anak.
    Hashmap map;
    const char* seeds[] = {"50", "30", "70", "20", "40", "60", "80",
                           "10", "25", "35", "45", "55", "65", "75", "90"};
    for (std::size_t i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        check(map.add(seeds[i], std::string("v") + seeds[i]),
              "seed insert succeeds");
    }
    check(map.validate(reason), "seeded Hashmap valid");

    check(!map.remove("does-not-exist"), "removing unknown key returns false");
    check(map.remove("10"), "remove leaf succeeds");
    check(map.validate(reason), "valid after removing leaf");
    check(map.remove("60"), "remove node with one child succeeds");
    check(map.validate(reason), "valid after removing one-child node");
    check(map.remove("30"), "remove node with two children succeeds");
    check(map.validate(reason), "valid after removing two-child node");
    check(map.size() == 12, "size decreases correctly");
    check(!map.contains("10") && !map.contains("60") && !map.contains("30"),
          "removed keys are gone");

    // Hapus seluruh isi dengan urutan acak dan validasi setiap langkah.
    const std::vector<std::string> keys = map.keys();
    for (std::size_t i = 0; i < keys.size(); ++i) {
        check(map.remove(keys[i]), "bulk remove succeeds");
        if (!map.validate(reason)) {
            check(false, ("invalid after remove: " + reason).c_str());
            break;
        }
    }
    check(map.size() == 0, "all entries removed");
    check(map.validate(reason), "empty Hashmap valid after bulk remove");

    Hashmap reuse;
    check(reuse.add("baru", "new"), "Hashmap reusable after clear/remove");
    check(reuse.size() == 1, "reused Hashmap size correct");
    check(reuse.validate(reason), "reused Hashmap valid");
}

void testGimmickPolymorphism() {
    std::cout << "[TEST] Hashmap EasterEgg pointer polymorphism" << std::endl;

    CountingEgg counter;
    Hashmap map;
    map.add("test", "placeholder", &counter);

    EasterEgg* fromMap = nullptr;
    std::string value;
    check(map.search("TEST", value, fromMap), "egg pointer searchable");
    check(fromMap == &counter, "exact egg pointer returned");
    if (fromMap != nullptr) {
        fromMap->renderUI(nullptr);
        fromMap->renderUI(nullptr);
    }
    check(counter.calls == 2, "virtual renderUI called through base pointer");
}

void testHashDictionary(const std::string& dataPath) {
    std::cout << "[TEST] HashDictionary two-way search" << std::endl;

    HashDictionary dictionary;
    std::string message;
    check(dictionary.load(dataPath, message),
          ("hash dictionary loaded: " + message).c_str());
    check(dictionary.size() >= 15, "at least 15 terms loaded");
    check(dictionary.validate(message), "both Hashmap instances valid");
    check(dictionary.isHashBackend(), "backend reports hash mode");
    check(std::string(dictionary.backendName()) == "Hash Map",
          "backend name is Hash Map");

    LookupResult enToId = dictionary.lookup("  SEGMENTATION   FAULT ",
                                           Direction::EnglishToIndonesian);
    check(enToId.found, "EN->ID finds segmentation fault with odd spacing");
    check(enToId.translation == "kesalahan segmen", "EN->ID translation");

    LookupResult idToEn = dictionary.lookup("KESALAHAN SEGMEN",
                                            Direction::IndonesianToEnglish);
    check(idToEn.found, "ID->EN is case-insensitive");
    check(idToEn.translation == "segmentation fault", "ID->EN translation");
    check(!idToEn.description.empty(), "description present");
    check(!idToEn.category.empty(), "category present");

    LookupResult wrongDirection = dictionary.lookup("memory leak",
                                                    Direction::IndonesianToEnglish);
    check(!wrongDirection.found, "wrong direction returns not found");

    check(!dictionary.lookup("", Direction::IndonesianToEnglish).found,
          "empty query handled");
    check(!dictionary.lookup("does not exist",
                             Direction::EnglishToIndonesian).found,
          "unknown term handled");

    const std::vector<std::string> idSuggestions =
        dictionary.suggestions("ke", Direction::IndonesianToEnglish, 5);
    check(!idSuggestions.empty(), "ID autocomplete returns suggestions");
    bool suggestionsSorted = true;
    for (std::size_t i = 1; i < idSuggestions.size(); ++i) {
        if (idSuggestions[i - 1] > idSuggestions[i]) {
            suggestionsSorted = false;
            break;
        }
    }
    check(suggestionsSorted, "autocomplete suggestions are sorted");

    const std::vector<std::string> enSuggestions =
        dictionary.suggestions("MEM", Direction::EnglishToIndonesian, 5);
    check(!enSuggestions.empty(), "EN autocomplete is case-insensitive");
    check(enSuggestions[0] == "memory leak", "autocomplete prefix matches");

    const std::vector<HashBucketView> buckets =
        dictionary.bucketNodes(Direction::EnglishToIndonesian);
    check(!buckets.empty(), "bucket snapshot provided for visualizer");
    check(dictionary.treeNodes(Direction::EnglishToIndonesian).empty(),
          "hash visualizer keeps bucket mode");

    std::size_t bucketEntries = 0;
    for (std::size_t i = 0; i < buckets.size(); ++i) {
        bucketEntries += buckets[i].keys.size();
    }
    check(bucketEntries == dictionary.size(),
          "bucket snapshot contains all entries");
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string dataPath = (argc > 1) ? argv[1] : "data/dictionary.csv";

    std::cout << "=== STRUKDAT GROUP 1 - HASHMAP TEST SUITE ===" << std::endl;
    testBasicAddSearch();
    testSequentialAndReverseInsert();
    testRotationsAndRecoloring();
    testRemove();
    testGimmickPolymorphism();
    testHashDictionary(dataPath);

    if (failures == 0) {
        std::cout << "ALL HASHMAP TESTS PASSED" << std::endl;
        return EXIT_SUCCESS;
    }

    std::cout << failures << " CHECK(S) FAILED" << std::endl;
    return EXIT_FAILURE;
}
