#pragma once
// Singly-linked FIFO queue, written from scratch.
// The Iterator lets us walk the queue without removing elements.
#include <stdexcept>

template <typename T>
class Queue {
    struct Node {
        T data;
        Node* next;
        Node(const T& v) : data(v), next(nullptr) {}
    };

    Node* head_;   // front of the queue
    Node* tail_;   // back of the queue
    int size_;

public:
    class Iterator {
        Node* cur_;
    public:
        Iterator(Node* n) : cur_(n) {}
        T& operator*() { return cur_->data; }
        T* operator->() { return &cur_->data; }
        Iterator& operator++() { cur_ = cur_->next; return *this; }
        bool operator!=(const Iterator& other) const { return cur_ != other.cur_; }
        bool operator==(const Iterator& other) const { return cur_ == other.cur_; }
    };

    Queue() : head_(nullptr), tail_(nullptr), size_(0) {}
    ~Queue() { clear(); }

    // A queue owns its nodes, so copying is not allowed.
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& value) {
        Node* n = new Node(value);
        if (tail_ == nullptr) head_ = n;
        else tail_->next = n;
        tail_ = n;
        size_++;
    }

    T dequeue() {
        if (head_ == nullptr) throw std::underflow_error("queue is empty");
        Node* n = head_;
        T value = n->data;
        head_ = n->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete n;
        size_--;
        return value;
    }

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }

    void clear() {
        while (head_ != nullptr) {
            Node* n = head_;
            head_ = n->next;
            delete n;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    Iterator begin() { return Iterator(head_); }
    Iterator end() { return Iterator(nullptr); }
};
