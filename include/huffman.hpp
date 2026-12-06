
#ifndef HUFFMAN_HPP
#define HUFFMAN_HPP

#include <cstdint>
#include <string>

// Represents a Huffman tree node
struct Node {
    unsigned char minByte;
    unsigned char byte;
    uint64_t frequency;

    Node* left;
    Node* right;

    // Leaf constructor
    Node(unsigned char b, uint64_t f)
        : minByte(b),
          byte(b),
          frequency(f),
          left(nullptr),
          right(nullptr) {}

    // Parent constructor
    Node(Node* l, Node* r)
        : minByte(l->minByte < r->minByte ? l->minByte : r->minByte),
          byte(0),
          frequency(l->frequency + r->frequency),
          left(l),
          right(r) {}
};

// Custom priority ordering
struct Compare {
    bool operator()(const Node* a, const Node* b) const {

        if (a->frequency != b->frequency) {
            return a->frequency > b->frequency;
        }

        return a->minByte > b->minByte;
    }
};

// Build Huffman tree
Node* buildTree(const uint64_t freq[256]);

void generateCodes(
    const Node* root,
    std::string code,
    std::string codes[256]
);

void freeTree(Node* root);

#endif
