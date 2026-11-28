// File:    src/containers/MinHeap.h
// Owner:   Rabia
// Purpose: Array binary min-heap for Dijkstra. Root at 0, children of i at
//          2i+1 and 2i+2, parent at (i-1)/2. T needs operator<.
#ifndef RESQGRID_MIN_HEAP_H
#define RESQGRID_MIN_HEAP_H

#include "DynamicArray.h"

template <typename T>
class MinHeap {
public:
    void push(const T& value) {
        items.push_back(value);
        siftUp(items.size() - 1);
    }

    // take out the smallest item; false if the heap is empty
    bool popMin(T& out) {
        if (items.size() == 0) {
            return false;
        }
        out = items[0];
        items[0] = items[items.size() - 1];   // last item goes to the root
        items.pop_back();
        if (items.size() > 0) {
            siftDown(0);
        }
        return true;
    }

    bool top(T& out) const {
        if (items.size() == 0) {
            return false;
        }
        out = items[0];
        return true;
    }

    void clear()         { items.clear(); }
    bool isEmpty() const { return items.size() == 0; }
    int  size() const    { return items.size(); }

private:
    void swapAt(int i, int j) {
        T tmp = items[i];
        items[i] = items[j];
        items[j] = tmp;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!(items[i] < items[parent])) {
                break;
            }
            swapAt(i, parent);
            i = parent;
        }
    }

    void siftDown(int i) {
        int n = items.size();
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;
            if (left < n && items[left] < items[smallest]) {
                smallest = left;
            }
            if (right < n && items[right] < items[smallest]) {
                smallest = right;
            }
            if (smallest == i) {
                break;
            }
            swapAt(i, smallest);
            i = smallest;
        }
    }

    DynamicArray<T> items;
};

#endif // RESQGRID_MIN_HEAP_H
