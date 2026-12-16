#ifndef LAB_QUEUES_HPP
#define LAB_QUEUES_HPP
#include "lab_common.hpp"

using namespace std;


// Lab 5: Linked queue. Insert at rear and remove from front (FIFO).
class LinkedQueue {
    struct Node {
        int value;
        Node *next;
    };
    Node *frontNode = nullptr;
    Node *rearNode =  nullptr;
    size_t count = 0;

public:
    LinkedQueue() {} // front and rear start at nullptr.
    // Owning pointers must not be copied; otherwise two objects could delete the same nodes.
    // Prevent copying an owning pointer structure (avoids deleting the same nodes twice).
    LinkedQueue(const LinkedQueue &) = delete;
    LinkedQueue &operator=(const LinkedQueue &) = delete;
    ~LinkedQueue() {
        while (!empty()) pop();
    }
    bool empty() const {
        return frontNode == nullptr;
    }
    size_t size() const {
        return count;
    }
    // Enqueue: attach the new booking ID at the rear  .
    void push(int value) {
        Node *newNode = new Node;
        newNode->value = value;
        newNode->next = nullptr;
        if (rearNode == nullptr) {
            frontNode = newNode;
        } else {
            rearNode->next = newNode;
        }
        rearNode = newNode;
        count++;
    }
    // Dequeue: first passenger in the queue is the first to receive a seat.
    int pop() {
        if (empty()) return 0;
        Node *temp = frontNode;
        int value = temp->value;
        frontNode = frontNode->next;
        if (frontNode == nullptr) rearNode = nullptr;
        delete temp;
        count--;
        return value;
    }
    int front() const {
        if (empty()) return 0;
        return frontNode->value;
    }
    // Cancel a waiting booking without changing the order of other passengers.
    bool remove(int value) {
        Node *previous = nullptr;
        Node *current = frontNode;
        while (current != nullptr) {
            if (current->value == value) {
                if (previous == nullptr) frontNode = current->next;
                else previous->next = current->next;
                if (rearNode == current) rearNode = previous;
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }
    vector<int> values() const {
        vector<int> result;
        Node *current = frontNode;
        while (current != nullptr) {
            result.push_back(current->value);
            current = current->next;
        }
        return result;
    }
};

// Fixed-size circular array queue: BFS enqueues each station at most once.
class ArrayQueue {
    vector<int> arr;
    size_t frontIndex = 0;
    size_t rearIndex = 0; // index where the next item will be inserted
    size_t count = 0;

public:
    ArrayQueue(size_t capacity) {
        if (capacity == 0) capacity = 1;
        arr.resize(capacity);
    }
    bool empty() const { return count == 0; }
    bool full() const { return count == arr.size(); }
    // Wrap rear around to index zero when it reaches the end of the array.
    bool push(int value) {
        if (full()) return false;
        arr[rearIndex] = value;
        rearIndex = (rearIndex + 1) % arr.size();
        count++;
        return true;
    }
    int pop() {
        if (empty()) return 0;
        int value = arr[frontIndex];
        frontIndex = (frontIndex + 1) % arr.size();
        count--;
        return value;
    }
};

#endif
