
#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <queue>
#include <vector>

struct Node {

    Node* buildTree(const uint64_t freq[256]);
    
    unsigned char byte;
    uint64_t frequency;

    Node* left;
    Node* right;

    // Leaf constructor
    Node(unsigned char b, uint64_t f)
        : byte(b),
          frequency(f),
          left(nullptr),
          right(nullptr) {}

    // Parent constructor
    Node(Node* l, Node* r)
        : byte(0),
          frequency(l->frequency + r->frequency),
          left(l),
          right(r) {}
};

// Custom priority ordering
struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->frequency > b->frequency;
    }
};

#endif
