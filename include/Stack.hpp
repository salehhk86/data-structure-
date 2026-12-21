#pragma once
// Singly-linked LIFO stack, written from scratch.
// The Iterator walks from the top to the bottom without removing anything.
#include <stdexcept>

template <typename T>
class Stack {
    struct Node {
        T data;
        Node* next;
        Node(const T& v, Node* n) : data(v), next(n) {}
    };

    Node* top_;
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

    Stack() : top_(nullptr), size_(0) {}
    ~Stack() { clear(); }

    // A stack owns its nodes, so copying is not allowed.
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        top_ = new Node(value, top_);   // new node points to the old top
        size_++;
    }

    T pop() {
        if (top_ == nullptr) throw std::underflow_error("stack is empty");
        Node* n = top_;
        T value = n->data;
        top_ = n->next;
        delete n;
        size_--;
        return value;
    }

    T& top() {
        if (top_ == nullptr) throw std::underflow_error("stack is empty");
        return top_->data;
    }

    bool empty() const { return size_ == 0; }
    int size() const { return size_; }

    void clear() {
        while (top_ != nullptr) {
            Node* n = top_;
            top_ = n->next;
            delete n;
        }
        size_ = 0;
    }

    Iterator begin() { return Iterator(top_); }
    Iterator end() { return Iterator(nullptr); }
};
