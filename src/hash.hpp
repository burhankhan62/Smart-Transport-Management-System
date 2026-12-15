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