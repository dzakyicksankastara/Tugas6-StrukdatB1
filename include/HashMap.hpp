#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "DictionaryTypes.hpp"
#include "EasterEgg.hpp"
#include "TextUtil.hpp"

/**
 * ============================================================================
 * HASHMAP (SESUAI UML "9 Hashmap.pdf")
 * ============================================================================
 * Materi Hashmap memakai Node bergaya Red-Black Tree:
 *   - key, value
 *   - left, right, parent
 *   - red (true = RED, false = BLACK)
 *
 * Class Hashmap menyimpan root:Node dan menyediakan operasi:
 *   - add(key, value)          -> BST insert + fix-up Red-Black
 *   - remove(key)              -> BST delete + fix-up Red-Black
 *   - rotateToLeft(current)    -> rotasi kiri
 *   - rotateToRight(current)   -> rotasi kanan
 *
 * Dengan demikian struktur data yang dipakai benar-benar mengikuti algoritma
 * pada materi, bukan std::unordered_map / std::map.
 *
 * Catatan visualizer: GUI lama menampilkan distribusi bucket (djb2). Supaya
 * tampilan GUI tidak berubah, Hashmap tetap menyediakan snapshot bucket yang
 * dihitung dari seluruh key untuk kebutuhan visualisasi saja. Struktur
 * penyimpanan sebenarnya tetap Red-Black Tree di atas.
 */
struct HashRecord {
    std::string key;
    std::string translation;  // value:Object pada UML
    std::string description;
    std::string category;
    EasterEgg* gimmick = nullptr;
};

class Hashmap {
public:
    struct Node {
        std::string key;
        std::string value;  // value:Object pada UML (di kamus: terjemahan)
        std::string description;
        std::string category;
        EasterEgg* gimmick = nullptr;  // non-owning

        bool red = true;
        Node* left = nullptr;
        Node* right = nullptr;
        Node* parent = nullptr;

        // Getter/setter mengikuti UML Node.
        bool isRed() const { return red; }
        void setRed(bool value) { red = value; }
        const std::string& getKey() const { return key; }
        const std::string& getValue() const { return value; }
        Node* getLeft() const { return left; }
        Node* getRight() const { return right; }
        Node* getParent() const { return parent; }
    };

    static constexpr std::size_t kInitialCapacity = 32;
    static constexpr double kMaxLoadFactor = 0.75;

    Hashmap();
    ~Hashmap();

    Hashmap(const Hashmap&) = delete;
    Hashmap& operator=(const Hashmap&) = delete;

    // Operasi utama sesuai UML Hashmap.
    bool add(const std::string& key,
             const std::string& value,
             EasterEgg* gimmick = nullptr);
    bool add(const HashRecord& record);
    bool remove(const std::string& key);

    // Alias agar tetap nyaman dipakai oleh kode kamus/tes lama.
    bool insert(const std::string& key,
                const std::string& value,
                EasterEgg* gimmick = nullptr) {
        return add(key, value, gimmick);
    }
    bool insert(const HashRecord& record) { return add(record); }
    bool erase(const std::string& key) { return remove(key); }

    bool search(const std::string& key,
                std::string& outValue,
                EasterEgg*& outGimmick) const;
    bool search(const std::string& key, HashRecord& out) const;
    bool contains(const std::string& key) const;

    void clear();

    std::size_t size() const { return size_; }
    int height() const;
    const Node* findNode(const std::string& key) const;

    // Utilitas untuk autocomplete, visualizer, dan pengujian.
    std::vector<HashRecord> records() const;
    std::vector<std::string> keys() const;
    std::vector<std::string> inorderKeys() const;
    std::vector<NodeView> dumpNodes() const;

    // Snapshot bucket untuk mempertahankan tampilan visualizer Hash Map.
    std::vector<std::vector<std::string>> bucketContents() const;
    std::size_t bucketCount() const { return bucketCapacity_; }
    std::size_t capacity() const { return bucketCapacity_; }
    double loadFactor() const {
        return bucketCapacity_ == 0
                   ? 0.0
                   : static_cast<double>(size_) /
                         static_cast<double>(bucketCapacity_);
    }
    std::size_t rawHash(const std::string& key) const;
    std::size_t bucketIndexForKey(const std::string& key) const;

    // Validasi 5 properti Red-Black Tree + konsistensi parent/anak.
    bool validate(std::string& reason) const;

    // Rotasi publik sesuai UML. Node yang diberikan harus milik Hashmap ini.
    void rotateToLeft(Node* current);
    void rotateToRight(Node* current);

private:
    Node* root_;
    Node* nil_;
    std::size_t size_;
    std::size_t bucketCapacity_;  // hanya untuk snapshot visualizer
    std::vector<std::string> insertionOrder_;  // urutan tampilan bucket

    void destroy(Node* node);
    Node* searchNode(const std::string& normalizedKey) const;
    Node* minimum(Node* node) const;
    void transplant(Node* oldNode, Node* newNode);
    void insertFixUp(Node* node);
    void deleteFixUp(Node* node);
    void collectRecords(const Node* node, std::vector<HashRecord>& out) const;
    void collectKeys(const Node* node, std::vector<std::string>& out) const;
    void collectNodes(const Node* node,
                      const Node* parent,
                      int depth,
                      std::vector<NodeView>& out) const;
    int heightOf(const Node* node) const;

    struct ValidationState {
        bool ok = true;
        std::string reason;
    };
    ValidationState checkNode(const Node* node,
                              const std::string& lowerBound,
                              const std::string& upperBound,
                              bool hasLower,
                              bool hasUpper,
                              int depth,
                              int& blackHeight) const;

    void growBucketCapacityForVisualizer();

    static bool isPrime(std::size_t value);
    static std::size_t nextPrime(std::size_t value);
};

// ============================================================================
// Implementasi (header-only agar mudah dipakai lintas target build)
// ============================================================================

inline Hashmap::Hashmap()
    : root_(nullptr), nil_(nullptr), size_(0),
      bucketCapacity_(nextPrime(kInitialCapacity)) {
    // Sentinel NIL hitam, sama seperti algoritma Red-Black Tree pada materi.
    nil_ = new Node();
    nil_->key.clear();
    nil_->value.clear();
    nil_->red = false;
    nil_->left = nil_;
    nil_->right = nil_;
    nil_->parent = nil_;

    root_ = nil_;
}

inline Hashmap::~Hashmap() {
    destroy(root_);
    delete nil_;
    nil_ = nullptr;
    root_ = nullptr;
    size_ = 0;
    bucketCapacity_ = 0;
}

inline void Hashmap::destroy(Node* node) {
    if (node == nullptr || node == nil_) {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

inline bool Hashmap::add(const std::string& key,
                         const std::string& value,
                         EasterEgg* gimmick) {
    HashRecord record;
    record.key = key;
    record.translation = value;
    record.gimmick = gimmick;
    return add(record);
}

inline bool Hashmap::add(const HashRecord& record) {
    const std::string normalizedKey = TextUtil::normalizeKey(record.key);
    if (normalizedKey.empty()) {
        return false;
    }
    if (searchNode(normalizedKey) != nullptr) {
        return false;  // duplikat ditolak
    }

    // Kapasitas bucket hanya dipakai visualizer; pertumbuhannya meniru hash map
    // lama supaya jumlah bucket pada GUI tetap familiar.
    growBucketCapacityForVisualizer();

    Node* z = new Node();
    z->key = normalizedKey;
    z->value = record.translation;
    z->description = record.description;
    z->category = record.category;
    z->gimmick = record.gimmick;
    z->red = true;
    z->left = nil_;
    z->right = nil_;
    z->parent = nil_;

    // --- BST insert biasa ---
    Node* y = nil_;
    Node* x = root_;
    while (x != nil_) {
        y = x;
        if (z->key < x->key) {
            x = x->left;
        } else {
            x = x->right;
        }
    }

    z->parent = y;
    if (y == nil_) {
        root_ = z;
    } else if (z->key < y->key) {
        y->left = z;
    } else {
        y->right = z;
    }

    ++size_;
    insertionOrder_.push_back(normalizedKey);
    insertFixUp(z);
    return true;
}

inline bool Hashmap::remove(const std::string& key) {
    const std::string normalizedKey = TextUtil::normalizeKey(key);
    if (normalizedKey.empty() || root_ == nil_) {
        return false;
    }

    Node* z = searchNode(normalizedKey);
    if (z == nullptr) {
        return false;
    }

    for (std::size_t i = 0; i < insertionOrder_.size(); ++i) {
        if (insertionOrder_[i] == normalizedKey) {
            insertionOrder_.erase(insertionOrder_.begin() +
                                  static_cast<std::ptrdiff_t>(i));
            break;
        }
    }

    Node* y = z;
    bool yWasRed = y->red;
    Node* x = nil_;

    if (z->left == nil_) {
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == nil_) {
        x = z->left;
        transplant(z, z->left);
    } else {
        y = minimum(z->right);
        yWasRed = y->red;
        x = y->right;
        if (y->parent == z) {
            x->parent = y;
        } else {
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->red = z->red;
    }

    if (!yWasRed) {
        deleteFixUp(x);
    }

    delete z;
    --size_;
    return true;
}

inline void Hashmap::insertFixUp(Node* z) {
    while (z->parent->red) {
        Node* grandparent = z->parent->parent;

        if (z->parent == grandparent->left) {
            Node* uncle = grandparent->right;

            if (uncle->red) {
                z->parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                z = grandparent;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    rotateToLeft(z);
                }
                z->parent->red = false;
                z->parent->parent->red = true;
                rotateToRight(z->parent->parent);
            }
        } else {
            Node* uncle = grandparent->left;

            if (uncle->red) {
                z->parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                z = grandparent;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rotateToRight(z);
                }
                z->parent->red = false;
                z->parent->parent->red = true;
                rotateToLeft(z->parent->parent);
            }
        }
    }

    root_->red = false;
}

inline void Hashmap::deleteFixUp(Node* x) {
    while (x != root_ && !x->red) {
        if (x == x->parent->left) {
            Node* sibling = x->parent->right;

            // Sentinel tidak boleh diwarnai; naik ke parent.
            if (sibling == nil_) {
                x = x->parent;
                continue;
            }

            if (sibling->red) {
                sibling->red = false;
                x->parent->red = true;
                rotateToLeft(x->parent);
                sibling = x->parent->right;
            }

            if (!sibling->left->red && !sibling->right->red) {
                sibling->red = true;
                x = x->parent;
            } else {
                if (!sibling->right->red) {
                    sibling->left->red = false;
                    sibling->red = true;
                    rotateToRight(sibling);
                    sibling = x->parent->right;
                }
                sibling->red = x->parent->red;
                x->parent->red = false;
                sibling->right->red = false;
                rotateToLeft(x->parent);
                x = root_;
            }
        } else {
            Node* sibling = x->parent->left;

            if (sibling == nil_) {
                x = x->parent;
                continue;
            }

            if (sibling->red) {
                sibling->red = false;
                x->parent->red = true;
                rotateToRight(x->parent);
                sibling = x->parent->left;
            }

            if (!sibling->left->red && !sibling->right->red) {
                sibling->red = true;
                x = x->parent;
            } else {
                if (!sibling->left->red) {
                    sibling->right->red = false;
                    sibling->red = true;
                    rotateToLeft(sibling);
                    sibling = x->parent->left;
                }
                sibling->red = x->parent->red;
                x->parent->red = false;
                sibling->left->red = false;
                rotateToRight(x->parent);
                x = root_;
            }
        }
    }

    x->red = false;
}

inline void Hashmap::rotateToLeft(Node* x) {
    if (x == nullptr || x == nil_) {
        return;
    }

    Node* y = x->right;
    if (y == nil_) {
        return;  // tidak ada anak kanan yang bisa diangkat
    }

    x->right = y->left;
    if (y->left != nil_) {
        y->left->parent = x;
    }

    y->parent = x->parent;
    if (x->parent == nil_) {
        root_ = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    y->left = x;
    x->parent = y;
}

inline void Hashmap::rotateToRight(Node* y) {
    if (y == nullptr || y == nil_) {
        return;
    }

    Node* x = y->left;
    if (x == nil_) {
        return;  // tidak ada anak kiri yang bisa diangkat
    }

    y->left = x->right;
    if (x->right != nil_) {
        x->right->parent = y;
    }

    x->parent = y->parent;
    if (y->parent == nil_) {
        root_ = x;
    } else if (y == y->parent->right) {
        y->parent->right = x;
    } else {
        y->parent->left = x;
    }

    x->right = y;
    y->parent = x;
}

inline void Hashmap::transplant(Node* oldNode, Node* newNode) {
    if (oldNode->parent == nil_) {
        root_ = newNode;
    } else if (oldNode == oldNode->parent->left) {
        oldNode->parent->left = newNode;
    } else {
        oldNode->parent->right = newNode;
    }
    newNode->parent = oldNode->parent;
}

inline Hashmap::Node* Hashmap::searchNode(
    const std::string& normalizedKey) const {
    Node* current = root_;
    while (current != nil_) {
        if (normalizedKey == current->key) {
            return current;
        }
        if (normalizedKey < current->key) {
            current = current->left;
        } else {
            current = current->right;
        }
    }
    return nullptr;
}

inline Hashmap::Node* Hashmap::minimum(Node* node) const {
    while (node != nil_ && node->left != nil_) {
        node = node->left;
    }
    return node;
}

inline bool Hashmap::search(const std::string& key,
                            std::string& outValue,
                            EasterEgg*& outGimmick) const {
    HashRecord record;
    if (!search(key, record)) {
        return false;
    }
    outValue = record.translation;
    outGimmick = record.gimmick;
    return true;
}

inline bool Hashmap::search(const std::string& key, HashRecord& out) const {
    const std::string normalizedKey = TextUtil::normalizeKey(key);
    Node* found = searchNode(normalizedKey);
    if (found == nullptr) {
        return false;
    }

    out.key = found->key;
    out.translation = found->value;
    out.description = found->description;
    out.category = found->category;
    out.gimmick = found->gimmick;
    return true;
}

inline bool Hashmap::contains(const std::string& key) const {
    return searchNode(TextUtil::normalizeKey(key)) != nullptr;
}

inline const Hashmap::Node* Hashmap::findNode(
    const std::string& key) const {
    return searchNode(TextUtil::normalizeKey(key));
}

inline void Hashmap::clear() {
    destroy(root_);
    root_ = nil_;
    size_ = 0;
    bucketCapacity_ = nextPrime(kInitialCapacity);
    insertionOrder_.clear();
}

inline int Hashmap::heightOf(const Node* node) const {
    if (node == nullptr || node == nil_) {
        return 0;
    }
    const int leftHeight = heightOf(node->left);
    const int rightHeight = heightOf(node->right);
    return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

inline int Hashmap::height() const {
    return heightOf(root_);
}

inline void Hashmap::collectRecords(
    const Node* node, std::vector<HashRecord>& out) const {
    if (node == nullptr || node == nil_) {
        return;
    }
    collectRecords(node->left, out);

    HashRecord record;
    record.key = node->key;
    record.translation = node->value;
    record.description = node->description;
    record.category = node->category;
    record.gimmick = node->gimmick;
    out.push_back(record);

    collectRecords(node->right, out);
}

inline std::vector<HashRecord> Hashmap::records() const {
    std::vector<HashRecord> output;
    output.reserve(size_);
    collectRecords(root_, output);
    return output;
}

inline void Hashmap::collectKeys(const Node* node,
                                 std::vector<std::string>& out) const {
    if (node == nullptr || node == nil_) {
        return;
    }
    collectKeys(node->left, out);
    out.push_back(node->key);
    collectKeys(node->right, out);
}

inline std::vector<std::string> Hashmap::keys() const {
    std::vector<std::string> output;
    output.reserve(size_);
    collectKeys(root_, output);
    return output;
}

inline std::vector<std::string> Hashmap::inorderKeys() const {
    return keys();
}

inline void Hashmap::collectNodes(const Node* node,
                                  const Node* parent,
                                  int depth,
                                  std::vector<NodeView>& out) const {
    if (node == nullptr || node == nil_) {
        return;
    }

    NodeView view;
    view.key = node->key;
    view.red = node->red;
    view.depth = depth;
    view.parentKey = (parent != nullptr && parent != nil_) ? parent->key : "";
    view.leftKey = (node->left != nil_) ? node->left->key : "";
    view.rightKey = (node->right != nil_) ? node->right->key : "";
    out.push_back(view);

    collectNodes(node->left, node, depth + 1, out);
    collectNodes(node->right, node, depth + 1, out);
}

inline std::vector<NodeView> Hashmap::dumpNodes() const {
    std::vector<NodeView> output;
    output.reserve(size_);
    collectNodes(root_, nullptr, 0, output);
    return output;
}

inline std::size_t Hashmap::rawHash(const std::string& key) const {
    // djb2: hash = hash * 33 + c (dipakai untuk snapshot visualizer bucket)
    std::uint64_t hash = 5381;
    for (std::size_t i = 0; i < key.size(); ++i) {
        hash = ((hash << 5) + hash) +
               static_cast<std::uint64_t>(static_cast<unsigned char>(key[i]));
    }
    return static_cast<std::size_t>(hash);
}

inline std::size_t Hashmap::bucketIndexForKey(
    const std::string& key) const {
    if (bucketCapacity_ == 0) {
        return 0;
    }
    return rawHash(TextUtil::normalizeKey(key)) % bucketCapacity_;
}

inline std::vector<std::vector<std::string>> Hashmap::bucketContents() const {
    std::vector<std::vector<std::string>> output(bucketCapacity_);
    for (std::size_t i = 0; i < insertionOrder_.size(); ++i) {
        const std::size_t index = bucketIndexForKey(insertionOrder_[i]);
        if (index < output.size()) {
            // Prepend agar urutan rantai sama dengan hash map lama.
            output[index].insert(output[index].begin(), insertionOrder_[i]);
        }
    }
    return output;
}

inline void Hashmap::growBucketCapacityForVisualizer() {
    if (static_cast<double>(size_ + 1) >
        static_cast<double>(bucketCapacity_) * kMaxLoadFactor) {
        bucketCapacity_ = nextPrime(bucketCapacity_ * 2);
    }
}

inline bool Hashmap::isPrime(std::size_t value) {
    if (value < 2) {
        return false;
    }
    if (value == 2 || value == 3) {
        return true;
    }
    if (value % 2 == 0 || value % 3 == 0) {
        return false;
    }
    for (std::size_t factor = 5; factor * factor <= value; factor += 6) {
        if (value % factor == 0 || value % (factor + 2) == 0) {
            return false;
        }
    }
    return true;
}

inline std::size_t Hashmap::nextPrime(std::size_t value) {
    if (value < 2) {
        return 2;
    }
    while (!isPrime(value)) {
        ++value;
    }
    return value;
}

inline Hashmap::ValidationState Hashmap::checkNode(
    const Node* node,
    const std::string& lowerBound,
    const std::string& upperBound,
    bool hasLower,
    bool hasUpper,
    int depth,
    int& blackHeight) const {
    ValidationState state;

    if (node == nullptr) {
        state.ok = false;
        state.reason = "null child pointer outside NIL sentinel";
        return state;
    }

    if (node == nil_) {
        blackHeight = 1;
        return state;
    }

    if (depth > static_cast<int>(size_) + 2) {
        state.ok = false;
        state.reason = "tree depth exceeds node count (possible cycle)";
        return state;
    }

    if (node->red && (node->left->red || node->right->red)) {
        state.ok = false;
        state.reason = "red-red violation at key: " + node->key;
        return state;
    }

    if (node == root_) {
        if (node->parent != nil_) {
            state.ok = false;
            state.reason = "root parent is not NIL";
            return state;
        }
    } else if (node->parent == nullptr || node->parent == nil_) {
        state.ok = false;
        state.reason = "non-root node has invalid parent: " + node->key;
        return state;
    }

    if (node->left != nil_ && node->left->parent != node) {
        state.ok = false;
        state.reason = "left child parent mismatch at key: " + node->key;
        return state;
    }
    if (node->right != nil_ && node->right->parent != node) {
        state.ok = false;
        state.reason = "right child parent mismatch at key: " + node->key;
        return state;
    }

    if (hasLower && !(lowerBound < node->key)) {
        state.ok = false;
        state.reason = "BST lower bound violated at key: " + node->key;
        return state;
    }
    if (hasUpper && !(node->key < upperBound)) {
        state.ok = false;
        state.reason = "BST upper bound violated at key: " + node->key;
        return state;
    }

    int leftBlackHeight = 0;
    int rightBlackHeight = 0;

    state = checkNode(node->left, lowerBound, node->key, hasLower, true,
                      depth + 1, leftBlackHeight);
    if (!state.ok) {
        return state;
    }

    state = checkNode(node->right, node->key, upperBound, true, hasUpper,
                      depth + 1, rightBlackHeight);
    if (!state.ok) {
        return state;
    }

    if (leftBlackHeight != rightBlackHeight) {
        state.ok = false;
        state.reason = "black-height mismatch at key: " + node->key;
        return state;
    }

    blackHeight = leftBlackHeight + (node->red ? 0 : 1);
    return state;
}

inline bool Hashmap::validate(std::string& reason) const {
    reason.clear();

    if (root_ == nil_) {
        return true;
    }

    if (root_->red) {
        reason = "root is not black";
        return false;
    }

    int blackHeight = 0;
    const ValidationState state = checkNode(root_, "", "", false, false, 0,
                                            blackHeight);
    if (!state.ok) {
        reason = state.reason;
        return false;
    }
    return true;
}
