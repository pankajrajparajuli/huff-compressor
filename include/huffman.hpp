
#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <queue>
#include <vector>
#include <string>


// Represents a Huffman tree node
struct Node {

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


void generateCodes(
    const Node* root,
    std::string code,
    std::string codes[256]
);


// Custom priority ordering
struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->frequency > b->frequency;
    }
};

// Build Huffman tree
Node* buildTree(const uint64_t freq[256]);

#endif
