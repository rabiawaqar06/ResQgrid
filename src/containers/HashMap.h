// File:    src/containers/HashMap.h
// Owner:   Rabia
// Purpose: Map from a file ID to an internal index. Separate chaining with
//          h(k) = k mod m, m = smallest prime >= 2 * entries. insert() refuses
//          a key that is already there; that is how duplicate IDs are found.
#ifndef RESQGRID_HASH_MAP_H
#define RESQGRID_HASH_MAP_H

#include "DynamicArray.h"
#include "LinkedList.h"

template <typename V>
class HashMap {
public:
    struct Entry {
        int key;
        V   value;
    };

    HashMap() : count(0) {}

    // make m empty buckets, m = smallest prime >= 2 * n (at least 2)
    void init(int n) {
        int m = 2 * n;
        if (m < 2) {
            m = 2;
        }
        while (!isPrime(m)) {
            m++;
        }
        buckets.assign(m, LinkedList<Entry>());
        count = 0;
    }

    // false if the key is already there (the old value is kept)
    bool insert(int key, const V& value) {
        if (contains(key)) {
            return false;
        }
        Entry e;
        e.key = key;
        e.value = value;
        buckets[bucketOf(key)].pushBack(e);
        count++;
        return true;
    }

    bool find(int key, V& out) const {
        if (buckets.size() == 0) {
            return false;   // init() not called yet
        }
        const typename LinkedList<Entry>::Node* p = buckets[bucketOf(key)].first();
        while (p != nullptr) {
            if (p->value.key == key) {
                out = p->value.value;
                return true;
            }
            p = p->next;
        }
        return false;
    }

    bool contains(int key) const {
        V dummy = V();
        return find(key, dummy);
    }

    // empty every bucket but keep the bucket array
    void clear() {
        for (int i = 0; i < buckets.size(); i++) {
            buckets[i].clear();
        }
        count = 0;
    }

    int size() const        { return count; }
    int bucketCount() const { return buckets.size(); }

private:
    static bool isPrime(int m) {
        for (int d = 2; d * d <= m; d++) {
            if (m % d == 0) {
                return false;
            }
        }
        return true;
    }

    // k mod m, kept in 0..m-1 even for negative keys
    int bucketOf(int key) const {
        int m = buckets.size();
        int h = key % m;
        if (h < 0) {
            h += m;
        }
        return h;
    }

    DynamicArray<LinkedList<Entry>> buckets;
    int count;
};

#endif // RESQGRID_HASH_MAP_H
