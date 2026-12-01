// -- Written by Hamza: Min-heap priority queue used by Dijkstra shortest path search
#pragma once
#include "library.h"

struct HeapNode
{
    int weight;
    int hops;
    int index;
};

class MinHeap
{
private:
    HeapNode *arr;
    int cap;
    int count;

    // -- Compares two heap nodes by lower weight and fewer hops
    bool isBetter(const HeapNode &a, const HeapNode &b) const;
    // -- Doubles internal array capacity when heap becomes full
    void resize();
    // -- Restores min-heap property upward from the given index
    void heapifyUp(int i);
    // -- Restores min-heap property downward from the given index
    void heapifyDown(int i);

public:
    // -- Allocates initial heap storage with given starting capacity
    MinHeap(int initialCap = 16);
    // -- Frees dynamically allocated heap array
    ~MinHeap();

    // -- Disables copy construction
    MinHeap(const MinHeap &) = delete;
    // -- Disables copy assignment
    MinHeap &operator=(const MinHeap &) = delete;

    // -- Checks whether the heap contains no nodes
    bool isEmpty() const { return count == 0; }
    // -- Inserts a vertex candidate node into the min-heap
    void push(int weight, int hops, int index);
    // -- Removes and returns the minimum-cost heap node
    HeapNode pop();
};
