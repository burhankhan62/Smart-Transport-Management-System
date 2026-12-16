#ifndef LAB_STACKS_HPP
#define LAB_STACKS_HPP
#include "lab_common.hpp"

using namespace std;


// Lab 4: Array stack. topIndex = -1 means empty, exactly like the lab.
// A vector lets the underlying array grow when more undo records are needed.
class RoadStack {
    vector<RoadChange> arr;
    int topIndex = -1;

public:
    void push(RoadChange value) {
        if (topIndex + 1 == (int)arr.size()) arr.push_back(value);
        else arr[topIndex + 1] = value;
        topIndex++;
    }
    bool empty() const { return topIndex == -1; }
    RoadChange pop() {
        if (empty()) return RoadChange();
        RoadChange value = arr[topIndex];
        topIndex--;
        return value;
    }
    RoadChange top() const {
        if (empty()) return RoadChange();
        return arr[topIndex];
    }
};

class LinkedStack {
    struct Node {
        int value;
        Node *next;
    };
    Node *topNode = nullptr;

  public:
    LinkedStack() {} // top starts at nullptr.
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    LinkedStack(const LinkedStack &) = delete;
    LinkedStack &operator=(const LinkedStack &) = delete;
    ~LinkedStack() {
        while (!empty())
            pop();
    }
    void push(int v) {
        Node *newNode = new Node;
        newNode->value = v;
        newNode->next = topNode;
        topNode = newNode;
    }
    bool empty() const {
        return !topNode;
    }
    int pop() {
        if (empty())
            return 0; // Empty structure: return a default value.
        Node *old = topNode;
        int v = old->value;
        topNode = old->next;
        delete old;
        return v;
    }
};

#endif
