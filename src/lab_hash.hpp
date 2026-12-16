#ifndef LAB_HASH_HPP
#define LAB_HASH_HPP
#include "lab_common.hpp"
#include "lab_lists.hpp"
using namespace std;
struct Trip; // The vehicle record is defined in system.hpp.

// Integer-key hash table: separate chaining, with rehashing above a 0.75 load factor.
// Nodes are relinked (not copied), so pointers to stored values remain valid.
class UserHash {
    struct Node {
        int key;
        User value;
        Node *next;
        Node(int k, User v, Node *n) {
            key = k;
            value = v;
            next = n;
        }
    };
    vector<Node *> buckets;
    size_t count = 0;
    size_t index(const int &k, size_t n) const {
        // All project IDs are positive. Modulo gives a bucket index.
        long long key = k;
        if (key < 0) key = -key;
        return key % n;
    }
    // Rehash: move existing chain nodes to a larger bucket array.
    // Their addresses stay valid for all the stored records.
    void grow() {
        vector<Node *> fresh(buckets.size() * 2 + 1, nullptr);
        for (Node *n : buckets)
            while (n) {
                Node *next = n->next;
                size_t i = index(n->key, fresh.size());
                n->next = fresh[i];
                fresh[i] = n;
                n = next;
            }
        buckets.swap(fresh);
    }

    
  public:
    UserHash(size_t capacity = 17) {
        if (capacity == 0) capacity = 1;
        buckets.resize(capacity, nullptr);
    }
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    UserHash(const UserHash &) = delete;
    UserHash &operator=(const UserHash &) = delete;
    ~UserHash() {
        for (Node *n : buckets)
            while (n) {
                Node *old = n;
                n = n->next;
                delete old;
            }
    }
    User *find(const int &key) {
        for (Node *n = buckets[index(key, buckets.size())]; n; n = n->next)
            if (n->key == key)
                return &n->value;
        return nullptr;
    }
    User const *find(const int &key) const {
        for (const Node *n = buckets[index(key, buckets.size())]; n; n = n->next)
            if (n->key == key)
                return &n->value;
        return nullptr;
    }
    bool insert(int key, User value) {
        if (find(key))
            return false;
        // Grow once load factor would exceed 0.75 (3/4).
        if ((count + 1) * 4 > buckets.size() * 3)
            grow();
        size_t i = index(key, buckets.size());
        buckets[i] = new Node(key, value, buckets[i]);
        ++count;
        return true;
    }
    // Remove a chain node by reconnecting its previous node.
    bool erase(int key) {
        size_t bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        Node *previous = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) buckets[bucket] = current->next;
                else previous->next = current->next;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
    size_t size() const {
        return count;
    }
    // Collect keys by traversing every bucket and its chain.
    vector<int> keys() const {
        vector<int> result;
        for (size_t i = 0; i < buckets.size(); i++) {
            Node *current = buckets[i];
            while (current != nullptr) {
                result.push_back(current->key);
                current = current->next;
            }
        }
        return result;
    }
};

// Integer-key hash table: separate chaining, with rehashing above a 0.75 load factor.
// Nodes are relinked (not copied), so pointers to stored values remain valid.
class TripHash {
    struct Node {
        int key;
        Trip * value;
        Node *next;
        Node(int k, Trip * v, Node *n) {
            key = k;
            value = v;
            next = n;
        }
    };
    vector<Node *> buckets;
    size_t count = 0;
    size_t index(const int &k, size_t n) const {
        // All project IDs are positive. Modulo gives a bucket index.
        long long key = k;
        if (key < 0) key = -key;
        return key % n;
    }
    // Rehash: move existing chain nodes to a larger bucket array.
    // Their addresses stay valid for all the stored records.
    void grow() {
        vector<Node *> fresh(buckets.size() * 2 + 1, nullptr);
        for (Node *n : buckets)
            while (n) {
                Node *next = n->next;
                size_t i = index(n->key, fresh.size());
                n->next = fresh[i];
                fresh[i] = n;
                n = next;
            }
        buckets.swap(fresh);
    }

  public:
    TripHash(size_t capacity = 17) {
        if (capacity == 0) capacity = 1;
        buckets.resize(capacity, nullptr);
    }
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    TripHash(const TripHash &) = delete;
    TripHash &operator=(const TripHash &) = delete;
    ~TripHash() {
        for (Node *n : buckets)
            while (n) {
                Node *old = n;
                n = n->next;
                delete old;
            }
    }
    Trip *get(int key) const {
        int bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        while (current != nullptr) {
            if (current->key == key) return current->value;
            current = current->next;
        }
        return nullptr;
    }
    bool insert(int key, Trip * value) {
        if (get(key) != nullptr)
            return false;
        // Grow once load factor would exceed 0.75 (3/4).
        if ((count + 1) * 4 > buckets.size() * 3)
            grow();
        size_t i = index(key, buckets.size());
        buckets[i] = new Node(key, value, buckets[i]);
        ++count;
        return true;
    }
    // Remove a chain node by reconnecting its previous node.
    bool erase(int key) {
        size_t bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        Node *previous = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) buckets[bucket] = current->next;
                else previous->next = current->next;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
    size_t size() const {
        return count;
    }
    // Collect keys by traversing every bucket and its chain.
    vector<int> keys() const {
        vector<int> result;
        for (size_t i = 0; i < buckets.size(); i++) {
            Node *current = buckets[i];
            while (current != nullptr) {
                result.push_back(current->key);
                current = current->next;
            }
        }
        return result;
    }
};

// Integer-key hash table: separate chaining, with rehashing above a 0.75 load factor.
// Nodes are relinked (not copied), so pointers to stored values remain valid.
class BookingHash {
    struct Node {
        int key;
        Booking * value;
        Node *next;
        Node(int k, Booking * v, Node *n) {
            key = k;
            value = v;
            next = n;
        }
    };
    vector<Node *> buckets;
    size_t count = 0;
    size_t index(const int &k, size_t n) const {
        // All project IDs are positive. Modulo gives a bucket index.
        long long key = k;
        if (key < 0) key = -key;
        return key % n;
    }
    // Rehash: move existing chain nodes to a larger bucket array.
    // Their addresses stay valid for all the stored records.
    void grow() {
        vector<Node *> fresh(buckets.size() * 2 + 1, nullptr);
        for (Node *n : buckets)
            while (n) {
                Node *next = n->next;
                size_t i = index(n->key, fresh.size());
                n->next = fresh[i];
                fresh[i] = n;
                n = next;
            }
        buckets.swap(fresh);
    }

  public:
    BookingHash(size_t capacity = 17) {
        if (capacity == 0) capacity = 1;
        buckets.resize(capacity, nullptr);
    }
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    BookingHash(const BookingHash &) = delete;
    BookingHash &operator=(const BookingHash &) = delete;
    ~BookingHash() {
        for (Node *n : buckets)
            while (n) {
                Node *old = n;
                n = n->next;
                delete old;
            }
    }
    Booking *get(int key) const {
        int bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        while (current != nullptr) {
            if (current->key == key) return current->value;
            current = current->next;
        }
        return nullptr;
    }
    bool insert(int key, Booking * value) {
        if (get(key) != nullptr)
            return false;
        // Grow once load factor would exceed 0.75 (3/4).
        if ((count + 1) * 4 > buckets.size() * 3)
            grow();
        size_t i = index(key, buckets.size());
        buckets[i] = new Node(key, value, buckets[i]);
        ++count;
        return true;
    }
    // Remove a chain node by reconnecting its previous node.
    bool erase(int key) {
        size_t bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        Node *previous = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) buckets[bucket] = current->next;
                else previous->next = current->next;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
    size_t size() const {
        return count;
    }
    // Collect keys by traversing every bucket and its chain.
    vector<int> keys() const {
        vector<int> result;
        for (size_t i = 0; i < buckets.size(); i++) {
            Node *current = buckets[i];
            while (current != nullptr) {
                result.push_back(current->key);
                current = current->next;
            }
        }
        return result;
    }
};

// Integer-key hash table: separate chaining, with rehashing above a 0.75 load factor.
// Nodes are relinked (not copied), so pointers to stored values remain valid.
class HistoryHash {
    struct Node {
        int key;
        DoublyList * value;
        Node *next;
        Node(int k, DoublyList * v, Node *n) {
            key = k;
            value = v;
            next = n;
        }
    };
    vector<Node *> buckets;
    size_t count = 0;
    size_t index(const int &k, size_t n) const {
        // All project IDs are positive. Modulo gives a bucket index.
        long long key = k;
        if (key < 0) key = -key;
        return key % n;
    }
    // Rehash: move existing chain nodes to a larger bucket array.
    // Their addresses stay valid for all the stored records.
    void grow() {
        vector<Node *> fresh(buckets.size() * 2 + 1, nullptr);
        for (Node *n : buckets)
            while (n) {
                Node *next = n->next;
                size_t i = index(n->key, fresh.size());
                n->next = fresh[i];
                fresh[i] = n;
                n = next;
            }
        buckets.swap(fresh);
    }

  public:
    HistoryHash(size_t capacity = 17) {
        if (capacity == 0) capacity = 1;
        buckets.resize(capacity, nullptr);
    }
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    HistoryHash(const HistoryHash &) = delete;
    HistoryHash &operator=(const HistoryHash &) = delete;
    ~HistoryHash() {
        for (Node *n : buckets)
            while (n) {
                Node *old = n;
                n = n->next;
                delete old;
            }
    }
    DoublyList *get(int key) const {
        int bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        while (current != nullptr) {
            if (current->key == key) return current->value;
            current = current->next;
        }
        return nullptr;
    }
    bool insert(int key, DoublyList * value) {
        if (get(key) != nullptr)
            return false;
        // Grow once load factor would exceed 0.75 (3/4).
        if ((count + 1) * 4 > buckets.size() * 3)
            grow();
        size_t i = index(key, buckets.size());
        buckets[i] = new Node(key, value, buckets[i]);
        ++count;
        return true;
    }
    // Remove a chain node by reconnecting its previous node.
    bool erase(int key) {
        size_t bucket = index(key, buckets.size());
        Node *current = buckets[bucket];
        Node *previous = nullptr;
        while (current != nullptr) {
            if (current->key == key) {
                if (previous == nullptr) buckets[bucket] = current->next;
                else previous->next = current->next;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
    size_t size() const {
        return count;
    }
    // Collect keys by traversing every bucket and its chain.
    vector<int> keys() const {
        vector<int> result;
        for (size_t i = 0; i < buckets.size(); i++) {
            Node *current = buckets[i];
            while (current != nullptr) {
                result.push_back(current->key);
                current = current->next;
            }
        }
        return result;
    }
};
#endif